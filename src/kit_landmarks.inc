  // ---- known buildings of a city pack: what tools/cities/<name>.json says about them, or a mapper's tags ----
  // Any volume:   facade  curtain (all glass) | bands (rows of windows) | piers (upright ribs) | grid (single windows, "style" of M_FACADE) | columns | gothic | blank
  //               wall trim (colours) mat (brick stone plain metal ribbed) glass (tint of M_CURTAIN 0..6: teal bronze grey black green blue steel) pier pw pd (spacing, width, depth of ribs) sp out (share
  //               and depth of the wall between two floors) bal (0 none, 1 in pairs, 2 all round) rail slab (colours) G base (height, finish of the ground floor)
  //               roof (flat, peaks: "peak" metres up at the corners) cornice crenel parapet pyr (height of a pointed roof) sign signcol cyl (x,z,radius,foot,top,colour from the centre)
  //               gable (a pitched roof so high over the outline, parapet 0), dorm (dormers on each slope), dormw (width), dormrise (peak). seams (strips along a flat roof: how many) seamcol
  //               band (second colour, lower half of the wall between two floors) slot (blank only: width of one strip of glass up the middle of each wall), blankend (walls narrower than this are blank)
  //               fronts by compass bearing (show), or the main wall. gables (count above parapet), rise, coping, casing (colour around band windows), boards=none leaves the wall to the building sign.
  //               roundbay (width of paired windows under an arch on the top two floors), barrel (length of a glazed gallery from the left), fascia (colour of the shop band), awning (its projection)
  //               stairbays (glazed stair towers in place of arches on the main wall, numbered from one on the left)
  //               fasciaheight (height of a flat band), doorbay (one entrance, fraction of the front from the left), plinth (colour below the windows)
  //               endcrest (width of the rounded ends of the parapet), divider (spacing of walls between balconies on a continuous slab)
  //               mast: height of a roof flagpole
  //               dial (diameter of a clock in the top storey), lantern (height of the spike over an open frame instead of a solid pyramid)
  //               gabledoor (bearing of a short entrance wall with a high peak, street number and optional dial)
  //               frontonly (blank upper walls off the fronts), hood (colour of projecting window hoods between piers), bsay (a hanging sign, as on a shop)
  //               ribbon (width of a band of windows between full height glass bays), corewall (width of a solid centre panel on the fronts)
  //               forecourt (metres of paving from the wall, see shop_walk in city_bake.py)
  //               facade pairs: two narrow sashes, pw metres each, every bay metres
  // type:         church arena market station theatre shell cenotaph statue bowstring, each explained at its builder. face: compass bearing of the front.
  struct TownFront {
    mat4 X;      // x: out of the front, z: to its right as one leaves
    float a, b;  // half depth, half width
    vec3 at(float x, float y, float z) const { return xform(X, {x, y, z}); }
  };
  static TownFront townFront(const TownHouse &h, const TownLook &k, bool room = false) {  // room: keep off the street, see townRoom
    const TownBox q = room ? townRoom(h.p) : townBox(h.p, 0);
    vec2 d;
    if (k.has("face")) {
      const float f = k.num("face", 0) * PI / 180;
      d = {sinf(f), -cosf(f)};
    } else {  // the wall that looks at the street
      const vec2 a = h.p[h.main % h.p.size()], b = h.p[(h.main + 1) % h.p.size()];
      d = norm(vec2{b.y - a.y, a.x - b.x});
    }
    const vec2 v{-q.u.y, q.u.x};
    const float du = dot(q.u, d), dv = dot(v, d);
    const bool along = fabsf(du) >= fabsf(dv);
    const vec2 u = along ? q.u * (du < 0 ? -1.f : 1.f) : v * (dv < 0 ? -1.f : 1.f);
    return {mAt({q.c.x, CURB, q.c.y}, atan2f(u.y, u.x)), along ? q.a : q.b, along ? q.b : q.a};
  }
  MB on(const mat4 &X, vec3 o, vec3 n) { return facade(xform(X, o), xdir(X, cross(vec3{0, 1, 0}, n)), xdir(X, n)); }  // a wall seen from outside, o its lower left corner
  template <class F>
  void sides(const mat4 &X, vec3 lo, vec3 hi, F &&fn) {  // fn(wall, width, which): 0 front, 1 back, 2 right, 3 left
    fn(on(X, {hi.x, lo.y, hi.z}, {1, 0, 0}), hi.z - lo.z, 0);
    fn(on(X, {lo.x, lo.y, lo.z}, {-1, 0, 0}), hi.z - lo.z, 1);
    fn(on(X, {lo.x, lo.y, hi.z}, {0, 0, 1}), hi.x - lo.x, 2);
    fn(on(X, {hi.x, lo.y, lo.z}, {0, 0, -1}), hi.x - lo.x, 3);
  }
  void lump(const mat4 &X, vec3 lo, vec3 hi, Finish f, int skip = 4) {
    MB m = mb();
    m.X = X;
    m.st = f;
    m.bbox(lo, hi, skip);
  }
  void lumpSolid(const mat4 &X, vec3 lo, vec3 hi, int surf = SF_BRICK) {
    const vec3 c = xform(X, (lo + hi) * .5f);
    solid(SOL_BOX, {c.x, 0, c.z}, (hi - lo) * .5f, atan2f(X.m[2], X.m[0]), CURB + lo.y, CURB + hi.y, CURB + hi.y, surf);
  }
  static Finish townMat(const TownLook &k, unsigned col, const char *usual = "stone") {
    const std::string s = k.get("mat", usual);
    if (s == "wood") return siding(col);
    if (s == "split") return S(col, M_BRICK, .94f, 0, 1);  // courses of split stone
    return s == "brick" ? S(col, M_BRICK, .9f, 0, .5f) : s == "painted" ? S(col, M_BRICK, .9f, 0, .75f) : s == "metal" ? S(col, M_METAL, .45f, 0, .25f) : s == "ribbed" ? S(col, M_CORRUGATE, .6f) : s == "plain" ? S(col, M_STONE, .85f, 0, .055f) : S(col, M_STONE, .85f, 0, .6f);
  }
  // Glass wall with floors f metres high from y = g up.
  static void glassWall(MB &m, float x0, float x1, float y0, float y1, float z, int tint, float g, float f, int seed) {
    if (x1 - x0 < .02f || y1 - y0 < .02f) return;
    const float n = std::max(1.f, roundf((x1 - x0) / 1.6f)), u = seed * 64.f;
    auto v = [&](float y) { return 7.8f + (y - g) / f * 3.9f; };
    m.st = S(0x6a7478, M_CURTAIN, .9f, 0, tint / 8.f);
    m.quadUV({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}, {u, v(y0), u + n * 1.6f, v(y1)});
  }
  // Shape with a round or pointed top, w wide and h high in all, standing on (x, y).
  static void arch(MB &m, float x, float y, float w, float h, float z, Finish f, bool pointed = true, int seg = 5) {
    m.st = f;
    std::vector<vec2> p{{x - w * .5f, y}, {x + w * .5f, y}};
    const float up = pointed ? w * .87f : w * .5f, s = y + std::max(0.f, h - up), R = pointed ? w : w * .5f, end = pointed ? PI / 3 : PI / 2;
    for (int i = 0; i <= seg; i++) p.push_back({x + w * .5f - R + R * cosf(end * i / seg), s + R * sinf(end * i / seg)});
    for (int i = seg - 1; i >= 0; i--) p.push_back({x - w * .5f + R - R * cosf(end * i / seg), s + R * sinf(end * i / seg)});
    const uint32_t c = m.vert({x, s, z}, {0, 0, 1}, {x, s});
    for (vec2 q : p) m.vert({q.x, q.y, z}, {0, 0, 1}, q);
    for (uint32_t i = 0; i < p.size(); i++) m.tri(c, c + 1 + i, c + 1 + (i + 1) % (uint32_t)p.size());
  }
  static void disc(MB &m, float x, float y, float r, float z, Finish f, int seg = 20) {
    m.st = f;
    const uint32_t c = m.vert({x, y, z}, {0, 0, 1}, {x, y});
    for (int i = 0; i < seg; i++) m.vert({x + r * cosf(TAU * i / seg), y + r * sinf(TAU * i / seg), z}, {0, 0, 1}, {x + r * cosf(TAU * i / seg), y + r * sinf(TAU * i / seg)});
    for (int i = 0; i < seg; i++) m.tri(c, c + 1 + i, c + 1 + (i + 1) % seg);
  }
  static Finish leaded() { return S(0x26344a, M_METAL, .22f, .02f, .35f); }
  // Church window: stone surround, dark glass, tracery.
  static void lancet(MB &m, float x, float y, float w, float h, Finish trim, bool fine, unsigned bars = 0) {
    arch(m, x, y - .15f, w + .5f, h + .45f, .07f, trim);
    arch(m, x, y, w, h, .14f, leaded());
    if (!fine || !bars) return;
    m.st = S(bars, M_PLAIN, .7f);
    const int n = std::max(2, (int)(w / .75f));
    for (int i = 1; i < n; i++) {
      const float q = x - w * .5f + w * i / n, top = h - w * .87f * fabsf(q - x) / (w * .5f) - .1f;
      m.bbox({q - .04f, y, .14f}, {q + .04f, y + top, .2f}, 16);
    }
    for (float q = y + 1.2f; q < y + h - w * .8f; q += 1.2f) m.bbox({x - w * .5f, q - .03f, .14f}, {x + w * .5f, q + .03f, .19f}, 16);
  }
  static void rose(MB &m, float x, float y, float r, Finish trim, bool fine) {
    disc(m, x, y, r * 1.28f, .07f, trim, 28);
    disc(m, x, y, r, .14f, leaded(), 28);
    if (!fine) return;
    m.st = S(0xc8ccc8, M_STONE, .8f, 0, 1);
    auto ring = [&](vec2 c, float R, float t) {
      for (int i = 0; i < 16; i++) {
        const float a = TAU * i / 16, b = TAU * (i + 1) / 16;
        m.cyl({c.x + R * cosf(a), c.y + R * sinf(a), .16f}, {c.x + R * cosf(b), c.y + R * sinf(b), .16f}, t, t, 4, false);
      }
    };
    ring({x, y}, r * .98f, .1f);
    ring({x, y}, r * .24f, .07f);
    for (int i = 0; i < 12; i++) {
      const float a = TAU * i / 12;
      m.cyl({x + r * .24f * cosf(a), y + r * .24f * sinf(a), .16f}, {x + r * .62f * cosf(a), y + r * .62f * sinf(a), .16f}, .06f, .06f, 4, false);
      ring({x + r * .8f * cosf(a), y + r * .8f * sinf(a)}, r * .18f, .05f);
    }
  }
  static void merlons(MB &m, float w, float y, float size = .9f) {
    const int n = std::max(2, (int)roundf(w / (size * 2)));
    const float p = w / n;
    for (int i = 0; i < n; i++) m.bbox({(i + .22f) * p, y, -.45f}, {(i + .78f) * p, y + size, .06f}, 4);
  }
  void pinnacle(const mat4 &X, vec3 p, float r, float h, Finish shaft, Finish top) {
    MB m = mb();
    m.X = X;
    m.st = shaft;
    m.bbox({p.x - r, p.y, p.z - r}, {p.x + r, p.y + h * .3f, p.z + r}, 4);
    m.st = top;
    m.cyl({p.x, p.y + h * .3f, p.z}, {p.x, p.y + h, p.z}, r * 1.15f, .04f, 6, false);
  }
  // Pitched roof along x between x0 and x1, half width b, around z = c, with its two gable walls.
  void ridge(const mat4 &X, float x0, float x1, float c, float b, float y, float rise, Finish roof, Finish end, float ov = .35f) {
    MB m = mb();
    m.X = X;
    m.st = roof;
    const float e = y - ov * rise / b, h0 = x0 - ov * .5f, B = b + ov;
    m.quad({x0 - ov * .5f, e, c + B}, {x1 + ov * .5f, e, c + B}, {x1 + ov * .5f, y + rise, c}, {h0, y + rise, c});
    m.quad({x1 + ov * .5f, e, c - B}, {x0 - ov * .5f, e, c - B}, {h0, y + rise, c}, {x1 + ov * .5f, y + rise, c});
    m.st = end;
    m.quad({x1, y, c + b}, {x1, y, c - b}, {x1, y + rise, c}, {x1, y + rise, c});
    m.quad({x0, y, c - b}, {x0, y, c + b}, {x0, y + rise, c}, {x0, y + rise, c});
  }
  static float signShape(const TownLook &k) { return k.sign.z > 0 ? (k.sign.z - k.sign.x) / std::max(1e-4f, fabsf(k.sign.w - k.sign.y)) : 8; }  // width over height
  static void lettering(MB &m, const TownLook &k, float cx, float y, float w, float z, float emis = .06f) {  // centred, at most w wide
    const float h = std::min(w / signShape(k), w * .3f), q = h * signShape(k);
    if (k.sign.z > 0) decal(m, {cx - q * .5f, y, z}, {q, 0, 0}, {0, h, 0}, k.sign, emis, {1, 1, 1});
  }
  // One outside wall between two heights. m: its lower left corner; f: height of a floor; G: of the ground floor, 0 if there is none.
  void townSkin(MB &m, float w, float H, float G, int floors, const TownLook &k, unsigned wall, int seed, bool fine, bool ground, bool front) {  // ground: it begins at the pavement, not on a lower part
    const bool back = !front && k.has("frontonly");
    const std::string s = back || w < k.num("blankend", 0) ? "blank" : k.get("facade", "grid");
    const float f = (H - G) / std::max(1, floors), out = k.num("out", .25f);
    const unsigned trim = k.ink("trim", wall);
    const int tint = (int)k.num("glass", 2);
    const Finish W_ = townMat(k, wall);
    if (G > 0) {
      const std::string b = k.get("base", "glass");
      if (b == "glass" && w > 3) {
        glassWall(m, 0, w, .5f, G - .6f, -.6f, (int)k.num("baseglass", 3), 0, G, seed % 60);
        m.st = townMat(k, k.ink("basecol", trim));
        m.bbox({-.05f, 0, -.6f}, {w + .05f, .5f, .02f}, 16);
        m.bbox({-.05f, G - .6f, -.6f}, {w + .05f, G, .12f}, 16);
        const int n = std::max(1, (int)roundf(w / 6.5f));
        for (int i = 0; i <= n; i++) {
          const float x = clampf(i * w / n, .45f, w - .45f);
          m.bbox({x - .45f, .4f, -.6f}, {x + .45f, G - .5f, .05f}, 16);
        }
      } else {
        m.st = b == "stone" ? S(k.ink("basecol", trim), M_STONE, .85f, 0, 1) : townMat(k, k.ink("basecol", wall));
        if (fine) stainedWall(m, 0, w, 0, G, 0, .3f, 0), wallJoints(m, w, 0, G, m.st, (uint32_t)seed);
        else flatWall(m, 0, w, 0, G);
        if (fine && ground && b == "blank") wallGear(m, w, G, (uint32_t)seed);
        if (fine && w > 5 && b != "blank") {
          const int n = (int)(w / 4.2f);
          for (int i = 0; i < n; i++) {
            const float x = (i + .5f) * w / n;
            m.st = S(0xffffff, M_WINDOW, .1f);
            m.quadUV({x - .8f, 1.3f, .04f}, {x + .8f, 1.3f, .04f}, {x + .8f, G - .9f, .04f}, {x - .8f, G - .9f, .04f}, {(seed + i) * 3.1f + .75f, .9f, (seed + i) * 3.1f + 2.35f, 2.7f});
          }
        }
      }
    }
    if (s == "blank") {
      m.st = W_;
      if (fine) agedWall(m, 0, w, G, H, 0, .45f), wallJoints(m, w, G, H, W_, (uint32_t)seed);
      else flatWall(m, 0, w, G, H);
      if (fine && ground && G <= 0 && H > 3 && !k.has("slot") && !k.has("pier")) wallGear(m, w, H, (uint32_t)seed);
      if (const float q = k.num("slot", 0); q > 0 && w > q * 3) {
        glassWall(m, (w - q) * .5f, (w + q) * .5f, G + 1, H - 1.2f, .05f, tint, G, f, seed % 60);
      }
      if (!back && k.has("pier")) {
        const float pw = k.num("pw", .6f), pd = k.num("pd", .4f);
        const int n = std::max(1, (int)roundf(w / k.num("pier", 3.2f)));
        m.st = townMat(k, trim);
        for (int i = 0; i <= n; i++) {
          const float x = i * w / n;
          m.bbox({std::max(0.f, x - pw * .5f), G + .03f, 0}, {std::min(w, x + pw * .5f), H - .04f, pd}, 16);
        }
      }
      return;
    }
    if (s == "pairs") {
      const int n = w < 3.6f ? 0 : std::max(1, (int)roundf(w / std::max(4.f, k.num("bay", 5.2f))));
      const float a = std::min(k.num("pw", .92f), w / std::max(1, n) * .32f);
      std::vector<Pane_> win;
      m.st = W_;
      if (!fine) flatWall(m, 0, w, G, H);
      for (int i = 0; i < floors; i++)
        for (int j = 0; j < n; j++) {
          const float c = (j + .5f) * w / n;
          for (float x : {c - .67f * a, c + .67f * a}) {
            const Pane_ q{i, j, x, G + f * (i + .26f), a, f * .55f, false};
            if (fine) {
              win.push_back(q);
              sashWindow(m, q, trim, .14f, (seed + (i * n + j) * 3 + (x > c)) % 600, 0, 0);
              m.st = S(trim, M_STONE, .8f);
              m.bbox({x - a * .5f - .09f, q.y - .12f, -.14f}, {x + a * .5f + .09f, q.y, .11f}, 16);
              for (float edge : {x - a * .5f, x + a * .5f})
                m.bbox({edge - .05f, q.y, -.14f}, {edge + .05f, q.y + q.h, .04f}, 16);
            } else {
              m.st = S(0x363938, M_PLAIN, .3f);
              flatWall(m, x - a * .5f, x + a * .5f, q.y, q.y + q.h, .05f);
            }
          }
        }
      if (fine) m.st = W_, piercedWall(m, 0, w, G, H, 0, win, .14f, .35f);
      if (ground) m.st = S(trim, M_STONE, .8f), m.bbox({0, 0, 0}, {w, .48f, .08f}, 16);
      return;
    }
    if (s == "gothic") {  // stone or brick with rows of pointed windows, "pier" metres apart
      m.st = W_;
      flatWall(m, 0, w, G, H);
      const int n = (int)(w / k.num("pier", 4.6f));
      for (int i = 0; i < floors; i++)
        for (int j = 0; j < n; j++) lancet(m, (j + .5f) * w / n, G + i * f + f * .24f, k.num("pw", 1.3f), f * .6f, S(k.ink("stone", 0xc8c0b0), M_STONE, .85f, 0, 1), fine && f * .6f > 2, k.ink("tracery", 0));
      return;
    }
    if (s == "grid" || s == "columns") {
      Lot l;
      l.seed = seed % 60;
      l.mat = M_FACADE;
      l.style = (int)k.num("style", s == "columns" ? 1 : k.is("mat", "brick") ? 2 : 4);
      l.wall = wall;
      l.G = G;
      l.F = f;
      townWindows(m, l, w, G, H, k.num("bay", 3.2f));
      if (s == "columns" && w > 6) {
        const float bay = k.num("pier", 4.8f), r = k.num("pw", .55f), y1 = H - k.num("top", 2.2f);
        const int n = std::max(1, (int)roundf(w / bay));
        for (int i = 0; i <= n; i++) {
          const float x = clampf(i * w / n, r, w - r);
          m.st = S(trim, M_STONE, .8f, 0, 1);
          if (fine) {
            m.cyl({x, G + .5f, 0}, {x, y1 - .8f, 0}, r, r * .88f, 12, false);
            m.bbox({x - r * 1.25f, G, 0}, {x + r * 1.25f, G + .5f, r * 1.3f}, 16);
            m.bbox({x - r * 1.35f, y1 - .8f, 0}, {x + r * 1.35f, y1, r * 1.35f}, 16);
          } else
            m.bbox({x - r, G, 0}, {x + r, y1, r}, 16);
        }
        m.st = S(trim, M_STONE, .8f, 0, 1);
        m.bbox({-.4f, y1, 0}, {w + .4f, y1 + 1.0f, .6f}, 16);
        m.bbox({-.9f, y1 + 1.0f, 0}, {w + .9f, y1 + 1.5f, 1.15f}, 16);
      }
    } else {
      glassWall(m, 0, w, G, H, 0, tint, G, f, seed % 60);
      if (s == "bands" || s == "piers") {
        const float sp = k.num("sp", s == "bands" ? .45f : .3f) * f;
        m.st = townMat(k, s == "piers" ? k.ink("span", wall) : wall);
        const float o = s == "piers" ? out * .4f : out;
        const float bay = k.num("ribbon", 0);
        if (bay > 0) {  // glass turns the corners and runs up between the banks of windows
          const int n = std::max(1, (int)roundf(w / (bay + 4)));
          const float r = std::min(bay, w / n - 4) * .5f;
          if (r > .5f)
            for (int j = 0; j < n; j++) {
              const float x = w * (j + .5f) / n;
              for (int i = 0; i <= floors; i++) {
                const float y = G + i * f;
                m.bbox({x - r, std::max(G, y - sp * .45f), 0}, {x + r, std::min(H, y + sp * .55f), o}, 16);
              }
            }
        } else for (int i = 0; i <= floors; i++) {
          const float y = G + i * f;
          const float y0 = std::max(G, y - sp * .45f), y1 = std::min(H - .05f, y + sp * .55f);
          m.bbox({-o, y0, 0}, {w + o, y1, o}, fine ? 16 | 32 : 16);
          if (fine) {  // rain off the windows runs down it
            const Finish keep = m.st;
            stainedWall(m, -o, w + o, y0, y1, o, 0, i < floors ? .42f : .25f), wallJoints(m, w, y0, y1, keep, (uint32_t)seed, o);
            m.st = keep;
          }
        }
        if (k.has("band")) {
          m.st = townMat(k, k.ink("band", wall));
          for (int i = 0; i <= floors; i++) {
            const float y0 = std::max(G, G + i * f - sp * .45f), y1 = std::min(H - .05f, G + i * f - sp * .05f);
            if (y1 > y0 + .1f) m.bbox({-o - .06f, y0, 0}, {w + o + .06f, y1, o + .06f}, 0);
          }
        }
      }
      if (s == "piers" || k.has("pier")) {
        const float pw = k.num("pw", .6f), pd = k.num("pd", .4f);
        const int n = std::max(1, (int)roundf(w / k.num("pier", 3.2f)));
        m.st = townMat(k, k.has("pier") && s == "curtain" ? trim : wall);
        for (int i = 0; i <= n; i++) {
          const float x = i * w / n;
          m.bbox({std::max(-pd, x - pw * .5f), G + .03f, 0}, {std::min(w + pd, x + pw * .5f), H - .04f, pd}, 16);
        }
        if (front && k.has("hood") && w / n > pw + .5f && H - G > 5) {
          for (int i = 0; i < n; i++) {
            const float a = i * w / n + pw * .45f, b = (i + 1) * w / n - pw * .45f;
            m.st = S(k.ink("hood", 0x292928), M_PLAIN, .45f);
            m.bbox({a, H - 2.61f, 0}, {b, H - 1.32f, pd + .67f}, 16);
            if (fine) {
              m.st = S(0x55544e, M_METAL, .35f);
              const float x = (a + b) * .5f;
              flatWall(m, x - .054f, x + .054f, G + .65f, H - 2.6f, .075f);
              flatWall(m, a, b, G + 3.1f, G + 3.2f, .08f);
            }
          }
        }
        if (fine && s == "bands" && k.has("casing") && w / n > pw + .5f) {
          const float sp = k.num("sp", .45f) * f;
          m.st = S(k.ink("casing", 0xdddcd4), M_METAL, .48f);
          for (int i = 0; i < n; i++)
            for (int j = 0; j < floors; j++) {
              const float a = i * w / n + pw * .5f, b = (i + 1) * w / n - pw * .5f, y = G + j * f + sp * .55f, t = y + f - sp;
              m.bbox({a - .06f, y - .08f, 0}, {b + .06f, y + .04f, pd + .08f}, 16);
              flatWall(m, a, b, t - .07f, t, .065f);
              for (int q = 0; q <= 3; q++) {
                const float x = a + (b - a) * q / 3;
                flatWall(m, x - .04f, x + .04f, y, t, .08f);
              }
            }
        }
      }
    }
    const int bal = (int)k.num("bal", 0);
    if (bal && w > std::max(7.f, k.num("blankend", 0))) {
      const float D = k.num("bald", 1.5f), cell = bal == 2 ? w - .8f : 7.2f;
      const int n = bal == 2 ? 1 : std::max(1, (int)(w / cell));
      const Finish slab = S(k.ink("slab", 0xd8d6ce), M_PLAIN, .85f), rail = S(k.ink("rail", 0x9aa4a8), M_METAL, .3f, 0, .3f);
      if (const float gap = k.num("divider", 0); bal == 2 && gap > 1) {
        m.st = townMat(k, wall);
        for (int i = 0, bays = std::max(1, (int)roundf(cell / gap)); i <= bays; i++) {
          const float x = .4f + i * cell / bays;
          m.bbox({x - .12f, G, 0}, {x + .12f, H, D + .03f}, 16);
        }
      }
      for (int i = 0; i < floors; i++)
        for (int j = 0; j < n; j++) {
          const float c = (j + .5f) * w / n, hw = bal == 2 ? cell * .5f : 1.9f, y = G + i * f;
          m.st = slab;
          m.bbox({c - hw, y - .12f, 0}, {c + hw, y + .1f, D}, 16);
          m.st = rail;
          if (fine) {
            m.bbox({c - hw, y + .1f, D - .1f}, {c + hw, y + 1.1f, D - .04f}, 4);
            m.bbox({c - hw, y + .1f, 0}, {c - hw + .06f, y + 1.1f, D - .1f}, 20);
            m.bbox({c + hw - .06f, y + .1f, 0}, {c + hw, y + 1.1f, D - .1f}, 20);
          } else
            m.quad({c - hw, y + .1f, D}, {c + hw, y + .1f, D}, {c + hw, y + 1.1f, D}, {c - hw, y + 1.1f, D});
        }
    }
  }
  // Where the door is of a described building whose front, with its name on it, has no ground floor of its own: in the middle, or as near to it as nothing is built before the wall.
  // Below 0: it has none of ours. The described ones have theirs already, works and sheds are not entered from the street, and offices have a hedge there.
  static float namedDoor(const TownHouse &h, const TownLook &k, int e, float w, float G) {
    if (G > 0 || h.y0 > 0 || e != h.main || w < 6 || k.sign.z <= 0 || h.kind == TB_SHED || h.kind == TB_PLANT || h.kind == TB_OFFICE) return -1;
    const vec2 a = h.p[(e + 1) % h.p.size()], r = norm(h.p[e] - a), n{-r.y, r.x};
    float at = 0;
    for (auto &q : wards())
      if (wardOn(h, q, e, &at)) return -1;
    for (auto &q : gTown.thing) {
      const TownLook &t = gTown.looks[q.look];
      if ((t.is("type", "entrance") || t.is("type", "porch")) && fabsf(dot(q.p - a, n)) < 4 && dot(q.p - a, r) > -1 && dot(q.p - a, r) < w + 1) return -1;
    }
    std::vector<float> spot;
    for (float off = 0; off < w * .5f - 2.2f; off += 1.5f) spot.push_back(w * .5f + off), spot.push_back(w * .5f - off);
    std::vector<bool> shut(spot.size());
    const vec2 mid = a + r * (w * .5f);
    for (int i = gTown.ix(mid.x - 60); i <= gTown.ix(mid.x + 60); i++)
      for (int j = gTown.iz(mid.y - 60); j <= gTown.iz(mid.y + 60); j++)
        for (auto &o : gTown.get(i, j).house)
          if (o.y0 < 2.9f && o.p.size() > 2 && (o.y0 > 0 || o.H != h.H || len(o.p[0] - h.p[0]) > .1f))
            for (size_t c = 0; c < spot.size(); c++)
              for (float u : {-1.7f, 0.f, 1.7f})
                for (float out : {.3f, 1.8f}) shut[c] = shut[c] || houseOff(o, a + r * (spot[c] + u) + n * out) < .05f;
    for (size_t c = 0; c < spot.size(); c++)
      if (!shut[c]) return spot[c];
    return -1;
  }
  // Low edge and width of the letters on a front: over the door, and where windows are painted in rows on the wall between two of them, as M_FACADE has them.
  static vec2 lettersAt(const TownLook &k, float w, float H, float G, int floors, bool door) {
    float y = k.num("signy", G > 0 ? G + .2f : H * .6f), wide = std::min(w * .7f, k.num("signw", 14));
    const auto high = [&] { return std::min(wide / signShape(k), wide * .3f); };
    if (door && y < 3.1f) y = 3.1f;
    if (k.sign.z <= 0 || !k.is("facade", "grid")) return {y, wide};
    static const float row[8][2] = {{.76f, 2.97f}, {.71f, 2.85f}, {.95f, 2.45f}, {.72f, 2.92f}, {.62f, 3.04f}, {.98f, 3.18f}, {.58f, 3.24f}, {.76f, 3.02f}};  // sill and head with their stones, in a storey of 3.4
    const float *q = row[std::min(7, std::max(0, (int)k.num("style", k.is("mat", "brick") ? 2 : 4)))], F = (H - G) / floors, u = F / 3.4f, top = H - (k.has("cornice") ? .7f : .05f), mid = y + high() * .5f;
    float best = 1e9f, lo = 0, hi = 0;
    for (int i = 0; i <= floors; i++) {
      const float a = i ? G + (i - 1) * F + q[1] * u : G, b = i < floors ? G + i * F + q[0] * u : top;
      if (y >= a - (!i && G > 0 ? .8f : 0) && y + high() <= b) return {y, wide};  // no glass under them where they are
      if (b - a < .5f || (door && b < 3.5f)) continue;
      if (const float d = fabsf((a + b) * .5f - mid) + (i == floors ? 3 : 0); d < best)  // under the roof only if there is no room lower down
        best = d, lo = std::max(a, door ? 3.1f : a), hi = b;
    }
    if (best > 1e8f) return {y, wide};
    const float room = (hi - lo) * .78f;
    if (high() > room) wide *= room / high();
    return {(lo + hi - high()) * .5f, wide};
  }
  // A row of brick peaks capped in stone. The roof behind them stays flat.
  static void parapetGables(MB &m, const TownLook &k, float w, float y, unsigned wall, bool single = false) {
    const int n = single ? 1 : std::max(1, (int)k.num("gables", 1));
    const float bay = w / n, rise = single ? bay * .55f : k.num("rise", 1.6f);
    for (int i = 0; i < n; i++) {
      const float x = (i + .5f) * bay;
      m.st = townMat(k, wall);
      for (float z : {0.f, -.3f}) {
        const float r = z < 0 ? -bay * .5f : bay * .5f;
        m.quad({x - r, y, z}, {x + r, y, z}, {x, y + rise, z}, {x, y + rise, z});
      }
      m.st = S(k.ink("coping", 0xd6cbb6), M_STONE, .8f);
      for (float d : {-.5f, .5f}) strut(m, {x + d * bay, y, -.15f}, {x, y + rise, -.15f}, .48f, .16f, true);
    }
  }
  // The two sides of the arch light the rooms on either side of a small balcony.
  static void roundBays(MB &m, const TownLook &k, float w, float H, float f, unsigned wall, int seed, bool fine, bool main) {
    const int n = std::max(1, (int)roundf(w / k.num("roundbay", 7)));
    const float bay = w / n, a = std::min(.38f * bay, .72f * f), y = H - f;
    const Finish brick = townMat(k, wall), frame = S(0x403a33, M_METAL, .5f), slab = townMat(k, k.ink("slab", wall));
    const auto stairs = main ? k.nums("stairbays") : std::vector<float>{};
    m.st = brick;
    flatWall(m, 0, w, H - 2 * f, H);
    for (int i = 0; i < n; i++) {
      const float c = (i + .5f) * bay, b = a * .37f;
      if (std::find(stairs.begin(), stairs.end(), i + 1) != stairs.end()) {
        const float r = bay * .34f, lo = H - 2 * f, hi = H + .36f * f;
        m.st = frame;
        m.bbox({c - r, lo, -r * 1.8f}, {c + r, hi, .55f}, 4);
        glassWall(m, c - r, c + r, lo, hi, .59f, 3, lo, f, seed % 60 + i);
        m.st = slab;
        for (float x : {c - r, c + r}) m.bbox({x - .16f, lo, 0}, {x + .16f, hi, .74f}, 16);
        m.bbox({c - r - .2f, hi, -r * 1.8f}, {c + r + .2f, hi + .18f, .8f}, 0);
        m.st = brick;
        for (float x : {c - r * .33f, c + r * .33f}) {
          m.bbox({x - .29f, lo, .52f}, {x + .29f, hi, 1.03f}, 16);
        }
        continue;
      }
      arch(m, c, y, a * 2, f * .87f, .04f, frame, false);
      arch(m, c, y + .08f, a * 2 - .16f, f * .87f - .16f, .065f, S(0x425157, M_METAL, .15f, 0, .5f), false);
      glassWall(m, c - b, c + b, y, y + f * .87f, .1f, 3, y, f, seed % 60 + i);
      if (fine) {
        m.st = frame;
        flatWall(m, c - .04f, c + .04f, y, y + f * .87f, .15f);
        flatWall(m, c - b, c + b, y + f * .69f, y + f * .69f + .08f, .15f);
      }
      for (float d : {-1.f, 1.f}) {
        const float x = c + d * b, l = std::min(x, c + d * a), r = std::max(x, c + d * a);
        glassWall(m, l, r, y - f * .81f, y - .35f, .045f, 3, y - f, f, seed % 60 + i);
        if (fine) {
          m.st = frame;
          flatWall(m, l, r, y - f * .62f, y - f * .62f + .09f, .07f);
          m.bbox({x - .055f, y, 0}, {x + .055f, y + f * .87f, .16f}, 16);
        }
      }
      m.st = slab;
      m.bbox({c - a, y - .36f, 0}, {c + a, y + .39f, .14f}, 16);
      m.bbox({c - b - .14f, y - .4f, 0}, {c + b + .14f, y + 1.16f, 1.32f}, 16);
      if (fine) m.st = S(0xe2d4b8, M_STONE, .85f), m.bbox({c - b - .18f, y + 1.08f, -.02f}, {c + b + .18f, y + 1.21f, 1.37f}, 16);
    }
  }
  // Glazing turns up over a projecting gallery, with narrow metal ribs.
  static void barrelGlass(MB &m, float w, float y, float f, bool fine) {
    const float d = std::min(f * .48f, 1.55f);
    const vec2 p[] = {{d, 0}, {d, f - d}, {.87f * d, f - .5f * d}, {.5f * d, f - .13f * d}, {0, f}};
    const Finish frame = S(0x51483a, M_METAL, .4f);
    m.st = frame;
    m.bbox({0, y - .12f, 0}, {w, y, d}, 16);
    if (fine) {
      const float bar = y + (f - d) * .5f;
      m.bbox({0, bar - .04f, d}, {w, bar + .04f, d + .045f}, 16);
    }
    for (int i = 0; i < 4; i++) {
      const vec3 a{0, y + p[i].y, p[i].x}, b{0, y + p[i + 1].y, p[i + 1].x}, u{w, 0, 0};
      m.st = S(0x465a60, M_METAL, .14f, 0, .5f);
      m.quad(a, a + u, b + u, b);
      const vec3 c{0, y, 0};
      m.quad(c, a, b, c);
      m.quad(c + u, b + u, a + u, c + u);
      m.st = frame;
      strut(m, a, a + u, .09f, .08f);
      if (fine)
        for (int j = 0, n = std::max(1, (int)roundf(w)); j <= n; j++) {
          const vec3 v = u * ((float)j / n);
          strut(m, a + v, b + v, .055f, .065f);
        }
    }
  }
  static bool facesBearing(vec3 r, float a) {
    return -r.z * sinf(a * PI / 180) - r.x * cosf(a * PI / 180) > .97f;
  }
  static bool townShows(const TownHouse &h, const TownLook &k, int e, vec3 r) {
    if (!k.has("show")) return e == h.main;
    for (float a : k.nums("show"))
      if (facesBearing(r, a)) return true;
    return false;
  }
  // The clipped corner of a building can have an entrance of its own.
  void gableDoor(MB &m, const TownLook &k, float w, float H, unsigned wall, int seed, bool fine, float sill) {
    const float c = w * .5f, r = w * .18f;
    m.st = townMat(k, wall);
    flatWall(m, 0, w, 0, H);
    m.st = S(k.ink("coping", 0xddd4c2), M_STONE, .78f);
    for (float x : {.25f, w - .25f, c - r, c + r})
      m.bbox({x - .18f, 0, 0}, {x + .18f, H, .23f}, 16);
    m.bbox({c - r - .29f, 4.42f, 0}, {c + r + .29f, 4.57f, .3f}, 16);
    glassWall(m, c - r + .14f, c + r - .14f, 4.57f, H - .45f, .06f, 3, 4.57f, H - 5, seed % 60);
    m.st = S(0x898782, M_METAL, .48f);
    m.bbox({c - r - .18f, 2.81f, 0}, {c + r + .18f, 3.02f, 1.68f}, 16);
    if (fine) {
      flatWall(m, c - .04f, c + .04f, 4.57f, H - .45f, .1f);
      flatWall(m, c - r, c + r, H - 1.32f, H - 1.24f, .1f);
      for (float x : {c - r, c + r}) strut(m, {x, 3, 1.57f}, {x, 4.6f, .24f}, .046f, .046f);
      flatsDoor(m, c, wall, seed, .37f, false, sill);
    }
    if (k.has("number")) shopName(m, k.get("number"), 2, c, 3.74f, .08f, 2 * r - .42f, .75f, 0x302d29);
  }
  void townVolume(const TownHouse &h, const TownLook &k, bool fine) {
    const unsigned wall = k.ink("wall", 0xb8b0a0), trim = k.ink("trim", wall);
    const float Y = CURB + h.y0, H = h.H - h.y0, G = h.y0 > 0 ? 0 : std::min(H, k.num("G", H > 12 && !k.is("facade", "gothic") ? 4.5f : 0)), peak = k.num("peak", 0), par = peak > 0 ? 0 : k.num("parapet", .9f);
    const int floors = std::max(1, h.floors - (G > 0));
    const bool cr = k.has("crenel"), open = fine && k.has("open") && h.y0 <= 0;
    const Mark from = mark();
    townWalls(h, [&](MB &m, float w, int e, vec3 o, vec3 r) {
      o.y = Y;
      m = facade(o, r, cross(r, vec3{0, 1, 0}));
      const bool entry = k.has("gabledoor") && h.y0 <= 0 && w > 6 && H > 7 && par > 0 && facesBearing(r, k.num("gabledoor", 0));
      const bool front = !entry && townShows(h, k, e, r);
      const float door = front && k.has("doorbay") && w > 5 && h.y0 <= 0
          ? clampf(w * k.num("doorbay", .5f), 2, w - 2)
          : entry ? -1 : namedDoor(h, k, e, w, G);
      const float f = (H - G) / floors;
      const bool bays = front && k.num("roundbay", 0) > 3 && floors >= 3 && w > 5;
      // Office floors are level even where the pavement falls away along a block.
      const auto sill = [&](float x, float z) {
        if (!fine || h.y0 > 0) return 0.f;
        const vec3 p = o + r * x + cross(r, vec3{0, 1, 0}) * (z + .15f);
        return std::min(0.f, gTown.lift(p) - h.base);
      };
      if (entry) gableDoor(m, k, w, H, wall, h.seed + e, fine, sill(w * .5f, .37f));
      else townSkin(m, w, bays ? H - 2 * f : H, G, bays ? floors - 2 : floors, k, wall, h.seed + e, fine, h.y0 <= 0 && h.kind != TB_STORE && door < 0, front);
      if (!entry && h.y0 <= 0 && k.has("plinth")) {
        const float z = std::max(out_(k), k.num("pd", 0)) + .08f;
        m.st = S(k.ink("plinth", trim), M_STONE, .7f);
        m.bbox({-z, 0, 0}, {w + z, 1.04f, z}, 16);
        if (fine) m.bbox({-z, 1.04f, 0}, {w + z, 1.17f, z + .05f}, 16 | 8);
      }
      if (const float dial = k.num("dial", 0); (entry || (front && !k.has("gabledoor"))) && dial > 0 && w > dial) {
        const float x = w * .5f, y = entry ? H + par + dial * .35f : H - f * .5f, r = dial * .5f, z = std::max(out_(k), k.num("pd", 0)) + .06f;
        const Finish dark = S(0x262723, M_METAL, .5f);
        disc(m, x, y, r, z, dark, 24);
        disc(m, x, y, r * .93f, z + .04f, S(0xf4f0de, M_PLAIN, .55f, .12f), 24);
        m.st = dark;
        const vec3 c{x, y, z + .09f}, n{0, 0, 1};
        if (fine) for (int j = 0; j < 12; j++) {
          const vec3 d{r * cosf(j * TAU / 12), r * sinf(j * TAU / 12), 0};
          strip(m, c + d * .7f, c + d * .88f, n, r * (j % 3 ? .045f : .08f));
        }
        strip(m, c, c + vec3{.42f, .33f, 0} * r, n, r * .1f);
        strip(m, c, c + vec3{-.72f, -.18f, 0} * r, n, r * .065f);
      }
      if (const float core = k.num("corewall", 0); front && core > 0 && w > core + 5) {
        m.st = townMat(k, wall);
        m.bbox({(w - core) * .5f, G, 0}, {(w + core) * .5f, H, std::max(out_(k), k.num("pd", 0)) + .04f}, 16);
      }
      if (bays) roundBays(m, k, w, H, f, wall, h.seed + e, fine, e == h.main);
      if (front && G > 3 && w > 5 && k.has("fascia")) {
        m.st = S(k.ink("fascia", 0x202224), M_PLAIN, .48f);
        if (k.has("awning")) {
          const float z = k.num("awning", 1.25f);
          m.quad({0, G - .7f, z}, {w, G - .7f, z}, {w, G, 0}, {0, G, 0});
          m.quad({0, G, 0}, {w, G, 0}, {w, G - .7f, z}, {0, G - .7f, z});
          m.bbox({0, G - 1.42f, z - .09f}, {w, G - .7f, z});
        } else m.bbox({0, G - k.num("fasciaheight", 1), 0}, {w, G, .36f}, 16);
        if (fine && door < 0 && h.y0 <= 0)
          for (int j = 0, n = std::max(1, (int)roundf(w / 6.5f)); j < n; j += 2) {
            const float x = (j + .5f) * w / n;
            flatsDoor(m, x, 0x393939, h.seed + j, .16f, false, sill(x, .16f));
          }
      }
      if (front && e == h.main && k.num("barrel", 0) > 1) barrelGlass(m, std::min(w, k.num("barrel", 0)), G, f, fine);
      if (front && fine && w > 3 && k.has("bsay"))
        bladeSign(m, 0, w, {&k, nullptr, 0, 0}, k.get("bsay"), 0, 0x302f2e, 0xeeeae2);
      if (fine && e == h.main && w > 5 && Kit::dwelling(h)) flatsDoor(m, w * .5f, trim, h.seed, std::max(.2f, out_(k) + .12f));
      if (fine && door >= 0) {
        const float z = std::max(.2f, std::max(out_(k), k.num("pd", 0)) + (k.has("plinth") ? .21f : .12f));
        flatsDoor(m, door, trim, h.seed, z, !k.has("fascia"), sill(door, z));
      }
      if (front && w > 6 && (h.y0 <= 0 || k.has("sign"))) {
        const vec2 at = lettersAt(k, w, H, G, floors, door >= 0);
        const float z = std::max(out_(k), k.num("pd", 0)) + .12f;
        lettering(m, k, w * .5f, at.x, at.y, z);
        if (fine && k.has("subline")) shopName(m, k.get("subline"), 10, w * .5f, at.x - .27f, z, at.y, .42f, k.ink("signcol", 0xf0ece0), 0, false);
        if (fine && k.has("gables") && k.has("sign")) {
          const float y = at.x + at.y / signShape(k) + .18f;
          m.st = S(0x494844, M_METAL, .45f);
          for (int i = -2; i <= 2; i++) {
            const float x = w * .5f + i * at.y * .2f;
            m.bbox({x - .025f, y, 0}, {x + .025f, y + .05f, .67f}, 16);
            m.bbox({x - .1f, y - .13f, .58f}, {x + .1f, y + .06f, .72f});
          }
        }
      }
      if (peak > 0) {  // the skin goes on above the roof, lowest in the middle of each side
        glassWall(m, 0, w, H, H + .01f, 0, (int)k.num("glass", 2), G, H, h.seed % 60);
        const float t = std::min(w * .28f, 6.f);
        for (float s : {0.f, 1.f}) {
          const float a = s > 0 ? w - t : 0, y0 = s > 0 ? H : H + peak, y1 = s > 0 ? H + peak : H;
          for (float z : {0.f, -.3f}) {
            const uint32_t i = m.vert({a, H, z}, {0, 0, z < 0 ? -1.f : 1.f}, {a, 7.8f});
            m.vert({a + t, H, z}, {0, 0, z < 0 ? -1.f : 1.f}, {a + t, 7.8f});
            m.vert({a + t, y1, z}, {0, 0, z < 0 ? -1.f : 1.f}, {a + t, 7.8f + y1 - H});
            m.vert({a, y0, z}, {0, 0, z < 0 ? -1.f : 1.f}, {a, 7.8f + y0 - H});
            m.tri(i, i + 1, i + 2);
            m.tri(i, i + 2, i + 3);
          }
        }
      }
      if (par > 0) {
        m.st = townMat(k, trim);
        flatWall(m, 0, w, H, H + par);
        m.quad({w, H, -.3f}, {0, H, -.3f}, {0, H + par, -.3f}, {w, H + par, -.3f});
        if (entry || (front && k.has("gables")))
          parapetGables(m, k, w, H + par, trim, entry);
        else if (cr)
          merlons(m, w, H + par);
        else
          m.bbox({0, H + par - .02f, -.34f}, {w, H + par + .08f, .06f}, 3);
        if (const float a = k.num("endcrest", 0); front && a > 1 && 2 * a < w)
          for (float x : {.5f * a, w - .5f * a})
            roundCrest(m, x, H + par, .5f * a, k.num("rise", .7f), trim, fine, false);
      }
      if (k.has("cornice")) {
        const float c = k.num("cornice", 1);
        m.st = townMat(k, k.ink("cornicecol", trim));
        m.bbox({-c, H - .7f, 0}, {w + c, H + .1f, c}, 16);
      }
    });
    townRoof(h, Y + H, S(k.ink("roofcol", 0x5e5a54), M_ROOF, .9f));
    if (const float mast = k.num("mast", 0); mast > 2) {
      const TownBox q = townBox(h.p, 0);
      MB m = mb();
      m.X = mAt({q.c.x, Y + H, q.c.y}, -.42f);
      m.st = S(0x838781, M_METAL, .42f);
      m.cyl({0, 0, 0}, {0, mast, 0}, .09f, .05f, 6, false);
      const auto edge = [&](float x) { return vec3{x, mast - .14f - .06f * x, .26f * sinf(3 * x)}; };
      const vec3 v{0, 1.8f, 0};
      for (int j = 0; j < 8; j++) {
        const vec3 a = edge(j * .45f), b = edge((j + 1) * .45f);
        m.st = S(j < 2 || j >= 6 ? 0xc02426 : 0xeeeae2, M_CLOTH, .85f);
        m.quad(a - v, b - v, b, a), m.quad(b - v, a - v, a, b);
        if (j == 3 || j == 4) {
          m.st = S(0xc02426, M_CLOTH, .85f);
          for (float s : {-.02f, .02f}) {
            const vec3 c = edge(1.8f) - v * .5f + vec3{0, 0, s}, d = j == 3 ? a : b;
            const vec3 tip = d - v * .5f + vec3{0, 0, s}, u{0, .62f, 0};
            (s > 0) == (j == 3) ? m.quad(tip, c - u, c + u, tip) : m.quad(tip, c + u, c - u, tip);
          }
        }
      }
    }
    const float hollow = open ? townOpen(h, from) : 0;
    if (fine) townSolid(h, h.y0 > 0 ? Y - .3f : hollow > 0 ? Y + hollow : 0, Y + H);
    if (const float up = k.num("gable", 0); up > 0) {  // a pitched roof over the outline, its ridge the long way
      const TownBox q = townBox(h.p, 0);
      const mat4 X = mAt({q.c.x, CURB, q.c.y}, atan2f(q.u.y, q.u.x));
      ridge(X, -q.a, q.a, 0, q.b, h.H, up, S(k.ink("roofcol", 0x5e5a54), M_ROOF, .9f), townMat(k, wall), .25f);
      if (k.has("dorm") && up > 2)
        for (float side : {0.f, PI}) {
          MB m = mb();
          m.X = X * mYaw(side) * mTrans({-q.a, h.H, q.b - .85f});
          dormers(m, k, 2 * q.a, 0, up * .83f, h.seed, q.b * .65f);
        }
    }
    if (const int n = (int)k.num("seams", 0); n > 0) {  // strips along a low roof, where the pieces of the building meet
      const TownBox q = townBox(h.p, 0);
      MB m = mb();
      m.X = mAt({q.c.x, Y + H, q.c.y}, atan2f(q.u.y, q.u.x));
      m.st = S(k.ink("seamcol", 0x5a4438), M_ROOF, .9f);
      for (int i = 0; i < n; i++) m.bbox({-q.a + .3f, 0, lerp(-q.b, q.b, (i + 1.f) / (n + 1)) - .16f}, {q.a - .3f, .16f, lerp(-q.b, q.b, (i + 1.f) / (n + 1)) + .16f}, 0);
    }
    if (const float up = k.num("pyr", 0); up > 0) {
      const TownBox q = townBox(h.p, 0);
      const vec3 t{q.c.x, Y + H + up, q.c.y};
      MB m = mb();
      m.st = S(k.ink("roofcol", 0x5e5a54), M_METAL, .6f, 0, .2f);
      for (size_t i = 0; i < h.p.size(); i++) {
        const vec2 a = h.p[(i + 1) % h.p.size()], b = h.p[i];
        const vec3 u{a.x, Y + H + par, a.y}, v{b.x, Y + H + par, b.y};
        if (k.has("lantern")) {
          strut(m, u, t, .21f, .21f);
          strut(m, (u + v) * .5f, t, .13f, .13f);
          for (float p : {.12f, .48f}) strut(m, lerp(u, t, p), lerp(v, t, p), .16f, .18f);
          if (i == 0) m.cyl(t, t + vec3{0, k.num("lantern", 3), 0}, .13f, .055f, 6, false);
        } else m.quad(u, v, t, t);
      }
    }
    townCyl(h, k, fine);
  }
  static float out_(const TownLook &k) { return k.is("facade", "bands") || k.is("facade", "piers") ? k.num("out", .25f) : 0; }
  // Turrets, tanks and chimneys: x, z from the city centre, radius, foot, top, kind (0 plain, 1 battlements, 2 cone, 3 steel tank).
  void townCyl(const TownHouse &h, const TownLook &k, bool fine) {
    const std::vector<float> c = k.nums("cyl");
    for (size_t i = 0; i + 5 < c.size(); i += 6) {
      if (Waters::onDam({c[i], c[i + 1]})) continue;  // the piers are in kit_water.inc
      const vec3 p{c[i], CURB + c[i + 3], c[i + 1]}, q{c[i], CURB + c[i + 4], c[i + 1]};
      const float r = c[i + 2];
      const int kind = (int)c[i + 5];
      MB m = mb();
      m.st = kind == 3 ? S(k.ink("tank", 0xa8acae), M_METAL, .5f, 0, .5f) : townMat(k, k.ink("wall", 0xb8b0a0));
      m.cyl(p, q, r, r, fine ? 20 : 10, true);
      if (kind == 1)
        for (int j = 0, n = std::max(6, (int)(r * 4)); j < n; j++) {
          MB b = mb();
          b.X = mAt({p.x, q.y, p.z}, TAU * j / n);
          b.st = townMat(k, k.ink("trim", k.ink("wall", 0xb8b0a0)));
          b.bbox({r - .45f, -.1f, -r * .35f * 6 / n * 1.6f}, {r + .08f, .9f, r * .35f * 6 / n * 1.6f}, 4);
        }
      if (kind == 2) {
        m.st = S(k.ink("roofcol", 0x4a4e50), M_ROOF, .9f);
        m.cyl(q, q + vec3{0, r * 2.2f, 0}, r * 1.1f, .05f, 14, false);
      }
      if (fine && c[i + 3] < 3) solid(SOL_CYL, {p.x, 0, p.z}, {r, 0, r}, 0, 0, q.y, q.y, SF_BRICK);
    }
  }
  // church: aisles along the outline, a nave with a pitched roof through the middle.
  //   nave (half width) eave rise aisle (heights) tran tw (transept: how far forward of the middle, half width) apse roofcol tracery
  //   tower front | right | left | twin | none, ts (half width) th (height) crown pin | spire | pyramid | battlement, sh (height of spire) crowncol clock rose fleche
  //   paired: two lights per bay and a buttress between bays. slate: colour of the stripes across the roof
  void townChurch(const TownHouse &h, const TownLook &k, bool fine) {
    const Church C = churchPlan(h);
    const Mark from = mark();
    const TownFront &T = C.T;
    const bool whole = C.whole, open = C.open && fine;
    const unsigned trimc = C.trim;
    const Finish W_ = townMat(k, C.wall, "brick"), trim = S(trimc, M_STONE, .85f, 0, 1), roof = S(C.roof, M_ROOF, .9f);
    const float b = C.b, eave = C.eave, rise = C.rise, aisle = C.aisle, a = T.a;
    const unsigned bars = k.ink("tracery", 0);
    const bool paired = k.has("paired");
    auto pair = [&](MB &m, float x, float y, float h) {
      for (float d : {-.72f, .72f}) {
        lancet(m, x + d, y, .92f, h, trim, false);
        if (fine) {
          m.st = trim;
          flatWall(m, x + d - .035f, x + d + .035f, y, y + h - .14f, .17f);
          for (float t = y + 1; t < y + h - .7f; t += 1) flatWall(m, x + d - .46f, x + d + .46f, t, t + .045f, .17f);
        }
      }
    };
    if (!whole || aisle < eave - .5f) {
      townWalls(h, [&](MB &m, float w, int, vec3, vec3) {
        m.st = W_;
        flatWall(m, 0, w, 0, aisle);
        const int n = (int)(w / 4.4f);
        for (int i = 0; i < n; i++) {
          const float x = (i + .5f) * w / n;
          if (paired) pair(m, x, 1.5f, aisle - 2.6f);
          else lancet(m, x, 1.5f, 1.2f, aisle - 2.6f, trim, fine, bars);
          if (paired && i && fine) {
            const float p = i * w / n;
            const vec2 q = C.local(xform(m.X, {p, 0, 0}));
            bool free = fabsf(q.y) > b || q.x < C.nx0 || q.x > C.x1;  // none in the room, none on a portal
            for (auto &d : C.door) free &= len(q - d.p) > d.w * .5f + 1.25f;
            if (!free) continue;
            m.st = W_;
            m.bbox({p - .4f, 0, 0}, {p + .4f, aisle - .55f, .48f}, 16);
            lumpSolid(m.X, {p - .4f, 0, 0}, {p + .4f, aisle - .55f, .48f});
            m.st = trim;
            m.bbox({p - .45f, aisle - .65f, 0}, {p + .45f, aisle - .47f, .52f}, 16);
          }
        }
        if (!fine) return;
        m.st = trim;
        if (paired) m.bbox({0, 1.19f, 0}, {w, 1.39f, .15f}, 16);
        m.bbox({0, aisle - .35f, 0}, {w, aisle, .2f}, 16);
      });
      townRoof(h, CURB + aisle, roof);
      float back = -a + 1 + C.apse;
      if (C.apse > 0) {  // behind the crossing the walls are no wider than the nave: nothing for it to lie on
        float wide = a;
        for (vec2 q : h.p)
          if (const vec2 l = C.local({q.x, 0, q.y}); fabsf(l.y) > b + .5f) wide = std::min(wide, l.x);
        back = std::max(back, wide + .3f);
      }
      ridge(T.X, back, a - .4f, 0, std::min(T.b, b * 1.75f) - .3f, aisle, (eave - aisle) * 1.35f, roof, W_, .2f);  // what leans on the nave; its upper half is inside
    }
    const float nx0 = C.nx0, nx1 = C.nx1, base = whole ? 0 : aisle - .2f;
    auto portal = [&](MB &q, float x, float w, float y, bool shut) {
      y = std::max(y, Church::FL + Church::DH + w * .87f);  // under the point of the arch a door that is a door
      arch(q, x, 0, w + 1.6f, y + 1.5f, .06f, trim);
      arch(q, x, 0, w + .7f, y + .7f, .12f, S(rgb(trimc) * .75f, M_STONE, .85f, 0, 1));
      arch(q, x, 0, w, y, .18f, S(0x2a1c16, M_WOOD, .7f));
      if (fine && shut) lumpSolid(q.X, {x - w * .5f, 0, 0}, {x + w * .5f, y, .2f}, SF_WOOD);  // nobody stands in the leaf
    };
    sides(T.X, {nx0, 0, -b}, {nx1, eave, b}, [&](MB m, float w, int s) {
      m.st = W_;
      flatWall(m, 0, w, 0, eave);
      if (s < 2) return;
      const int n = Church::bays(w);
      for (int i = 0; i < n; i++) {
        const float x = (i + .5f) * w / n;
        bool door = false;
        for (auto &d : C.door) door |= d.bay == i && (d.n.y > 0) == (s == 2);
        if (door)
          portal(m, x, C.door.back().w, 0, !open);
        else if (paired)
          pair(m, x, base + 1.8f, eave - base - 2.7f);
        else
          lancet(m, x, base + (whole ? 1.8f : 1.1f), whole ? 1.5f : 1.9f, eave - base - (whole ? 3 : 1.7f), trim, fine, bars);
        if (fine && whole && i) {
          m.st = W_;
          m.bbox({i * w / n - .35f, 0, 0}, {i * w / n + .35f, eave * .82f, .7f}, 16);
          lumpSolid(m.X, {i * w / n - .35f, 0, 0}, {i * w / n + .35f, eave * .82f, .7f});
          m.st = trim;
          m.bbox({i * w / n - .4f, eave * .82f, 0}, {i * w / n + .4f, eave * .82f + .2f, .75f}, 16);
        }
      }
    });
    ridge(T.X, nx0, nx1, 0, b, eave, rise, roof, W_);
    auto stripes = [&](const mat4 &X, float l, float r, float span, float high) {
      MB q = mb();
      q.X = X;
      q.st = S(k.ink("slate", C.roof), M_ROOF, .85f);
      for (float s : {-1.f, 1.f})
        for (float t : {.16f, .47f, .78f}) {
          const vec3 A{l, eave + t * high + .055f, s * span * (1 - t)}, u{r - l, 0, 0}, v{0, high * .071f, -s * span * .071f};
          s > 0 ? q.quad(A, A + u, A + u + v, A + v) : q.quad(A + u, A, A + v, A + u + v);
        }
    };
    if (k.has("slate")) stripes(T.X, nx0, nx1, b, rise);
    if (C.apse > 0) {  // The three sides above the aisle meet at the end of the ridge.
      const float x = nx0 - C.apse;
      const vec3 p[] = {{nx0, 0, -b}, {x, 0, -b * .41f}, {x, 0, b * .41f}, {nx0, 0, b}}, peak{nx0, eave + rise, 0};
      MB q = mb();
      q.X = T.X;
      for (int i = 0; i < 3; i++) {
        const vec3 d = p[i + 1] - p[i], u{0, 1, 0};
        MB m = on(T.X, p[i], norm(cross(d, u)));
        const float w = len(d);
        m.st = W_;
        flatWall(m, 0, w, aisle - .1f, eave);
        pair(m, w * .5f, aisle + .9f, eave - aisle - 2);
        m.st = trim;
        for (float y : {aisle, eave - .3f}) m.bbox({0, y, -.15f}, {w, y + .29f, .19f}, 16);
        const vec3 A = p[i] + u * eave, B = p[i + 1] + u * eave;
        q.st = roof;
        q.quad(A, B, peak, peak);
        if (k.has("slate")) {
          q.st = S(k.ink("slate", C.roof), M_ROOF, .85f);
          for (float t : {.16f, .47f, .78f}) {
            const auto at = [&](vec3 a, float f) { return lerp(a, peak, f) + u * .055f; };
            q.quad(at(A, t), at(B, t), at(B, t + .071f), at(A, t + .071f));
          }
        }
      }
      q.st = W_;
      const vec3 up{0, aisle, 0};
      q.quad(p[3] + up, p[2] + up, p[1] + up, p[0] + up);
    }
    if (k.has("tran")) {
      const float c = k.num("tran", 0), tw = k.num("tw", b * .85f), L = k.num("tl", T.b);
      const mat4 Q = T.X * mTrans({c, 0, 0}) * mYaw(PI / 2);  // x: to the right
      sides(Q, {-L, 0, -tw}, {L, eave, tw}, [&](MB m, float w, int s) {
        m.st = W_;
        flatWall(m, 0, w, 0, eave);
        if (s > 1) return;
        if (k.has("rose")) {
          rose(m, w * .5f, eave + rise * .12f, tw * .42f, trim, fine);
          for (int i = -1; i < 2; i++) lancet(m, w * .5f + i * tw * (paired ? .36f : .5f), 3, 1.5f, eave * .5f, trim, fine, paired ? bars : 0);
        } else
          lancet(m, w * .5f, 2.2f, tw * 1.05f, eave + rise * .3f - 2, trim, fine, bars);
        if (!fine) return;
        for (float x : {0.f, w}) {
          m.st = W_;
          m.bbox({x - .6f, 0, -.6f}, {x + .6f, eave + 1, .6f}, 0);
          lumpSolid(m.X, {x - .6f, 0, -.6f}, {x + .6f, eave + 1, .6f});
        }
      });
      ridge(Q, -L, L, 0, tw, eave, rise * tw / b, roof, W_, .3f);
      if (k.has("slate")) stripes(Q, -L, L, tw, rise * tw / b);
      for (float x : {-L, L})
        for (float z : {-tw, tw}) pinnacle(Q, {x, eave + .8f, z}, .5f, 4.5f, W_, S(k.ink("crowncol", 0x8a8e90), M_METAL, .6f, 0, .2f));
    }
    // ---- the front
    const std::string &tw = C.tw, &crown = C.crown;
    const float ts = C.ts, th = C.th, sh = C.sh;
    const Finish cc = S(k.ink("crowncol", 0x3f5a4c), M_METAL, .6f, 0, .25f);
    {
      MB m = on(T.X, {nx1, 0, b}, {1, 0, 0});
      const float c = b;
      if (k.has("rose")) {
        rose(m, c, eave * .86f, b * .52f, trim, fine);
        arch(m, c, eave + rise * .42f, 1.9f, rise * .3f, .07f, trim);
      } else if (tw != "front")
        lancet(m, c, eave * .55f, b * .62f, eave * .45f + rise * .5f, trim, fine, bars ? bars : 0xd8d4c8);
      if (tw == "none" || tw == "right" || tw == "left" || tw == "twin" || tw == "steeple") {
        portal(m, c, C.door[0].w, std::min(4.4f, eave * .6f), !open);
        if (tw == "twin") {
          m.st = W_;  // porch with its own little gable
          const float y = eave * .52f;
          const uint32_t v = m.vert({c - 3.6f, y - 1, .035f}, {0, 0, 1}, {0, 0});
          m.vert({c + 3.6f, y - 1, .035f}, {0, 0, 1}, {7, 0});
          m.vert({c, y + 3.4f, .035f}, {0, 0, 1}, {3.5f, 4});
          m.tri(v, v + 1, v + 2);
          m.st = S(0x5a6468, M_METAL, .6f, 0, .2f);
          for (float s : {-1.f, 1.f}) m.cyl({c + s * 3.7f, y - 1.1f, .15f}, {c, y + 3.5f, .15f}, .16f, .16f, 5, false);
        }
      }
      if (fine && !open) {
        m.st = S(0xa8a49a, M_STONE, .85f, 0, 1);
        for (int i = 0; i < 3; i++) m.bbox({c - 3 - i * .4f, 0, 0}, {c + 3 + i * .4f, .48f - i * .16f, .8f + i * .4f + (tw == "front" ? ts * 1.2f : 0)}, 16);
      }
      auto tower = [&](float z, float x) {  // z: across, x: its front
        const vec3 lo{x - 2 * ts, 0, z - ts}, hi{x, th, z + ts};
        sides(T.X, lo, hi, [&](MB q, float w, int s) {
          q.st = W_;
          flatWall(q, 0, w, 0, th);
          const float bel = std::min(th * .28f, ts * 3.2f);  // belfry
          if (ts > 2.2f)
            for (float d : {-.24f, .24f}) {
              arch(q, w * (.5f + d), th - bel - ts * .35f, ts * .62f, bel, .07f, trim);
              arch(q, w * (.5f + d), th - bel - ts * .25f, ts * .42f, bel - .4f, .14f, S(0x1c1a1a, M_PLAIN, .9f));
            }
          else
            lancet(q, w * .5f, th - bel - ts * .3f, ts * .7f, bel, trim, fine);
          if (k.has("clock")) {
            disc(q, w * .5f, th - bel - ts * 1.25f, ts * .5f, .1f, S(trimc, M_STONE, .8f), 18);
            disc(q, w * .5f, th - bel - ts * 1.25f, ts * .4f, .16f, S(0xe8e8e0, M_PLAIN, .6f, .02f), 18);
            q.st = S(0x18181a, M_PLAIN, .5f);
            const float y = th - bel - ts * 1.25f;
            q.bbox({w * .5f - .05f, y, .2f}, {w * .5f + .05f, y + ts * .32f, .24f}, 16);
            q.bbox({w * .5f, y - .04f, .2f}, {w * .5f + ts * .24f, y + .04f, .24f}, 16);
          }
          if (s < 1) {
            lancet(q, w * .5f, th * .27f, ts * .75f, th * (k.has("clock") ? .15f : .22f), trim, fine, bars);
            portal(q, w * .5f, C.door[0].w, std::min(4.f, th * .15f), !open || tw != "front");
          } else
            lancet(q, w * .5f, th * .27f, ts * .6f, th * (k.has("clock") ? .15f : .2f), trim, fine);
          q.st = trim;
          for (float y : {th * .26f, th - bel - ts * .6f, th - .5f}) q.bbox({-.12f, y, 0}, {w + .12f, y + .3f, .16f}, 16);
          if (crown == "battlement" || crown == "pin") q.st = crown == "pin" ? trim : W_, merlons(q, w, th - .1f, ts * .3f);
        });
        MB q = mb();
        q.X = T.X;
        const vec3 c{x - ts, th, z};
        for (float sx : {-1.f, 1.f})
          for (float sz : {-1.f, 1.f}) {  // corner buttresses, thinner higher up
            const vec3 e{c.x + sx * ts, 0, c.z + sz * ts};
            q.st = W_;
            const float w0 = ts * .26f, w1 = ts * .19f;
            q.bbox({e.x - w0, 0, e.z - w0}, {e.x + w0, th * .55f, e.z + w0}, 4);
            if (fine && (sx > 0 || !open)) lumpSolid(T.X, {e.x - w0, 0, e.z - w0}, {e.x + w0, th * .55f, e.z + w0});
            q.bbox({e.x - w1, th * .55f, e.z - w1}, {e.x + w1, th, e.z + w1}, 4);
            if (crown == "pin" || crown == "spire") pinnacle(T.X, {e.x, th - .1f, e.z}, w1, crown == "pin" ? sh : ts * 1.2f, W_, crown == "pin" ? cc : trim);
          }
        q.st = roof;
        q.quad({c.x - ts, th - .2f, c.z + ts}, {c.x + ts, th - .2f, c.z + ts}, {c.x + ts, th - .2f, c.z - ts}, {c.x - ts, th - .2f, c.z - ts});
        q.st = cc;
        if (crown == "spire") q.cyl(c - vec3{0, .2f, 0}, c + vec3{0, sh, 0}, ts * .98f, .06f, 8, false);
        if (crown == "pyramid") {
          MB p = mb();
          p.X = T.X * mTrans(c) * mYaw(PI / 4);
          p.st = cc;
          p.cyl({0, -.1f, 0}, {0, sh, 0}, ts * 1.55f, .05f, 4, false);
        }
        if (fine && !(open && tw == "front")) lumpSolid(T.X, lo, hi);
      };
      if (tw == "front") tower(0, nx1 + C.out);
      if (tw == "right" || tw == "left") tower((T.b - ts) * (tw == "right" ? 1 : -1), nx1 + .5f);
      if (tw == "twin")
        for (float s : {-1.f, 1.f}) tower(s * (k.num("tz", T.b - ts)), nx1 + .7f);
      if (tw == "steeple" || k.has("fleche")) {
        const float x = tw == "steeple" ? nx1 - 2.2f : k.num("fleche", 0), y = eave + rise, w = tw == "steeple" ? 1.1f : k.num("fw", 1.7f), H = tw == "steeple" ? 6.5f : k.num("fh", 17);
        MB q = mb();
        q.X = T.X;
        q.st = S(0xd8d6cc, M_PLAIN, .7f);
        q.bbox({x - w, y - w * 1.4f, -w}, {x + w, y + H * .3f, w}, 4);
        if (fine && k.has("fleche"))
          sides(T.X, {x - w, y, -w}, {x + w, y + H * .3f, w}, [&](MB m, float width, int) {
            for (float f : {.25f, .75f}) arch(m, f * width, .3f, w * .55f, H * .23f, .04f, leaded());
          });
        q.st = tw == "steeple" ? cc : S(0x4a4e52, M_METAL, .6f, 0, .2f);
        q.cyl({x, y + H * .3f, 0}, {x, y + H, 0}, w * 1.25f, .04f, 8, false);
      }
    }
    if (open)
      churchOpen(h, C, from);
    else if (fine) {
      townSolid(h, 0, CURB + (whole ? eave : aisle));
      lumpSolid(T.X, {nx0, 0, -b}, {nx1, eave + rise * .4f, b});
    }
  }
  // arena: high (lower wall) top (of the roof) ent (how far right of the middle the doors are) entw (width of the entrance)
  void townArena(const TownHouse &h, const TownLook &k, bool fine) {
    const TownFront T = townFront(h, k);
    const unsigned wall = k.ink("wall", 0xc4b088), trim = k.ink("trim", 0xd8d0bc);
    const int tint = (int)k.num("glass", 0);
    const float H = h.H, lo = k.num("high", H * .55f), a = T.a, b = T.b;
    const Finish W_ = townMat(k, wall, "brick"), P = S(trim, M_STONE, .8f, 0, 1);
    townWalls(h, [&](MB &m, float w, int e, vec3, vec3) {
      m.st = S(rgb(wall) * .8f, M_STONE, .85f, 0, 1);
      flatWall(m, 0, w, 0, 1.2f, .05f);
      m.st = W_;
      flatWall(m, 0, w, 0, lo);
      const int n = (int)(w / 9);
      for (int i = 0; i < n; i++) {
        const float x = (i + .5f) * w / n;
        m.st = P;
        m.bbox({x - 3.4f, lo * .42f - .3f, 0}, {x + 3.4f, lo * .86f + .3f, .07f}, 16);
        glassWall(m, x - 3.1f, x + 3.1f, lo * .42f, lo * .86f, .16f, tint, 0, 3.6f, h.seed % 50 + i);
        m.st = W_;
        m.bbox({i * w / n - .6f, 0, 0}, {i * w / n + .6f, lo, .35f}, 16);
      }
      m.st = P;
      m.bbox({-.2f, lo - .5f, 0}, {w + .2f, lo + .4f, .4f}, 16);
    });
    townRoof(h, CURB + lo + .1f, S(0x8a8a86, M_ROOF, .9f));
    const float A = a - 6, B = b - 6, up = H - (H - lo) * .42f;
    sides(T.X, {-A, lo, -B}, {A, up, B}, [&](MB m, float w, int) {
      const float y = up - lo;
      m.st = W_;
      flatWall(m, 0, w, 0, y);
      glassWall(m, 4, w - 4, y * .3f, y * .8f, .12f, tint, 0, 3.6f, 7);
      m.st = P;
      m.bbox({-.3f, y - .4f, 0}, {w + .3f, y + .3f, .5f}, 16);
    });
    MB m = mb();
    m.X = T.X;
    m.st = S(k.ink("roofcol", 0xa4aaac), M_METAL, .5f, 0, .2f);
    const bool wide = B > A;  // the arch spans the shorter way
    const float R = wide ? A : B, L = wide ? B : A;
    const int N = 12;
    auto y = [&](float t) { return up + (H - up) * (1 - t * t); };
    for (int i = 0; i < N; i++) {
      const float s = -1 + 2.f * i / N, t = -1 + 2.f * (i + 1) / N;
      auto p = [&](float q, float l) { return wide ? vec3{q * (R + .6f), y(q), l} : vec3{l, y(q), q * (R + .6f)}; };
      if (wide)
        m.quad(p(s, L), p(t, L), p(t, -L), p(s, -L));
      else
        m.quad(p(t, -L), p(s, -L), p(s, L), p(t, L));
      for (float e : {-L, L}) {
        const vec3 q0 = p(s, e), q1 = p(t, e), g0{q0.x, up - .1f, q0.z}, g1{q1.x, up - .1f, q1.z};
        if ((e > 0) == wide)
          m.quad(g0, g1, q1, q0);
        else
          m.quad(g1, g0, q0, q1);
      }
    }
    // the entrance: a wall bowed outwards, tall window over the doors
    const float ew = k.num("entw", 34), ez = k.num("ent", 0), bow = 5, eh = lo + 2.5f;
    const int S_ = 8;
    for (int i = 0; i < S_; i++) {
      auto p = [&](int j) {
        const float t = -1 + 2.f * j / S_;
        return vec3{a - .5f + bow * (1 - t * t), 0, ez - t * ew * .5f};
      };
      const vec3 u = p(i), v = p(i + 1);
      const float w = len(v - u);
      MB q = facade(xform(T.X, u), xdir(T.X, norm(v - u)), xdir(T.X, norm(cross(v - u, vec3{0, 1, 0}))));
      const bool mid = i >= 3 && i <= 4;
      q.st = W_;
      flatWall(q, 0, w, mid ? eh - 2.8f : 0, eh);
      if (mid) {
        glassWall(q, 0, w, 3.6f, eh - 2.8f, -.1f, tint, 3.6f, 2.6f, 3);
        glassWall(q, 0, w, 0, 3.6f, -.1f, 2, 0, 3.6f, 4);
        q.st = S(0x9aa0a4, M_METAL, .4f, 0, .5f);
        q.bbox({0, 3.5f, 0}, {w, 3.75f, 2.6f}, 0);
      }
      q.st = P;
      q.bbox({-.1f, eh - .1f, -.4f}, {w + .1f, eh + .7f, .8f}, 0);
      if (fine) hold(q, {0, 0, -1.2f}, {w, eh, 0}, SF_BRICK, false);
      m.st = S(0x8a8a86, M_ROOF, .9f);
      const vec3 y_{0, eh, 0};
      m.quad(u + y_, v + y_, vec3{a - 3, eh, v.z}, vec3{a - 3, eh, u.z});
    }
    {
      MB q = on(T.X, {a + bow, 0, ez + 10}, {1, 0, 0});
      lettering(q, k, 10, eh - 2.6f, 14, .2f, .5f);
      if (fine)
        for (int i = 0; i < 5; i++) {
          q.st = S(0xa8a49a, M_STONE, .85f, 0, 1);
          q.bbox({-2.f - i * .5f, 0, 0}, {22.f + i * .5f, .75f - i * .15f, 2.f + i * .4f}, 16);
          if (!i) hold(q, {-2, 0, 0}, {22, .75f, 2}, SF_CONCRETE, false);
        }
    }
    if (fine) townSolid(h, 0, CURB + lo), lumpSolid(T.X, {-A, 0, -B}, {A, H - .8f, B});
  }
  // market: brick hall under one low gable, glass between brick piers, a clock tower before the middle of the front. th (tower), ts (half width)
  void townMarket(const TownHouse &h, const TownLook &k, bool fine) {
    const TownFront T = townFront(h, k);
    const float H = h.H, e = k.num("eave", H * .5f), a = T.a, b = T.b, ts = k.num("ts", 4), th = k.num("th", 26), D = k.num("hall", b * .72f);
    const Finish W_ = townMat(k, k.ink("wall", 0x9a4e34), "brick"), P = S(k.ink("trim", 0xc8c4b8), M_STONE, .8f, 0, 1), roof = S(k.ink("roofcol", 0x7e8486), M_METAL, .55f, 0, .3f);
    townWalls(h, [&](MB &m, float w, int, vec3, vec3) {
      m.st = P;
      flatWall(m, 0, w, 0, 1.3f, .06f);
      m.st = W_;
      flatWall(m, 0, w, 0, e);
      const int n = (int)(w / 6);
      for (int i = 0; i < n; i++) {
        const float x = (i + .5f) * w / n;
        glassWall(m, x - 1.9f, x + 1.9f, 1.4f, e - 1.2f, .12f, 2, 0, 3.4f, i + 9);
      }
      m.st = P;
      m.bbox({-.1f, e - .5f, 0}, {w + .1f, e, .35f}, 16);
    });
    townRoof(h, CURB + e, S(0x8a8c8a, M_ROOF, .9f));
    ridge(T.X, -a + 1, a - 1.5f, 0, D, e, H - e, roof, W_, .9f);
    if (k.has("side")) {  // a second gable to the right (sidez -1: left), with an arched door
      const float c = k.num("side", 0), r = 11;
      const mat4 Q = T.X * mTrans({c, 0, 0}) * mYaw(k.num("sidez", 1) * PI / 2);
      ridge(Q, 0, b + .3f, 0, r, e - .6f, 5, roof, W_, .8f);
      MB m = on(Q, {b + .3f, 0, r}, {1, 0, 0});
      m.st = W_;
      flatWall(m, 0, 2 * r, 0, e - .6f);
      arch(m, r, 0, 8.4f, 5.6f, .08f, P, false, 9);
      arch(m, r, 0, 7.4f, 5.1f, .16f, leaded(), false, 9);
      arch(m, r, e + .8f, 3.2f, 2, .08f, leaded(), false, 8);
      lettering(m, k, r - 7.4f, 3.6f, 5.5f, .1f);
      if (fine) lumpSolid(Q, {0, 0, -r}, {b + .3f, e + 2, r});
    }
    {  // glass under the slope of the front
      MB m = on(T.X, {a - 1.5f, 0, D}, {1, 0, 0});
      m.st = W_;
      flatWall(m, 0, 2 * D, 0, e + .1f);
      for (float s : {-1.f, 1.f})
        for (int i = 0; i < 3; i++) {
          const float w = (D - ts - 2) / 3, x0 = D + s * (ts + .8f + i * w) + (s < 0 ? -(w - .8f) : 0), x1 = x0 + w - .8f;
          auto y = [&](float x) { return e + (H - e) * (1 - fabsf(x - D) / D) - 1.3f; };
          glassWall(m, x0, x1, 4.2f, std::min(y(x0), y(x1)), .1f, 0, 0, 3.4f, 5 + i);
          glassWall(m, x0, x1, .4f, 3.6f, .12f, 2, 0, 3.6f, 9 + i);
        }
    }
    const float x1 = a + 1.5f, x0 = x1 - 2 * ts;
    sides(T.X, {x0, 0, -ts}, {x1, th, ts}, [&](MB m, float w, int s) {
      const float op = th * .74f;  // where the open lantern starts
      for (float x : {0.f, w - w * .22f}) {
        m.st = P;
        m.bbox({x, 0, -1.6f}, {x + w * .22f, th * .14f, .12f}, 16);
        m.st = W_;
        m.bbox({x, th * .14f, -1.6f}, {x + w * .22f, th - .1f, 0}, 0);
        m.st = P;
        for (float y : {op - 1.1f, th - 2.2f}) m.bbox({x - .05f, y, -1.65f}, {x + w * .22f + .05f, y + .9f, .1f}, 0);
      }
      m.st = W_;
      m.bbox({w * .22f, op - 1.6f, -1.2f}, {w * .78f, op, -.1f}, 0);
      m.bbox({w * .22f, th * .3f, -.6f}, {w * .78f, th * .42f, -.05f}, 0);
      glassWall(m, w * .22f, w * .78f, th * .42f, op - 1.6f, -.3f, 0, 0, 2.6f, 2);
      m.st = P;
      m.bbox({w * .22f, th - 1.5f, -1.4f}, {w * .78f, th - .1f, -.05f}, 0);
      if (s == 0) {
        disc(m, w * .5f, th * .53f, ts * .52f, .1f, S(0x18181a, M_METAL, .5f), 26);
        disc(m, w * .5f, th * .53f, ts * .46f, .17f, S(0xf0ece0, M_PLAIN, .5f, .05f), 26);
        disc(m, w * .5f, th * .53f, ts * .26f, .24f, S(0x18181a, M_METAL, .5f), 22);
        disc(m, w * .5f, th * .53f, ts * .22f, .3f, S(0xe0b040, M_PLAIN, .5f, .05f), 20);
        lettering(m, k, w * .5f, th * .31f, w * .92f, .16f, .1f);
        glassWall(m, w * .22f, w * .78f, .3f, th * .28f, -.4f, 2, 0, 3.6f, 1);
      } else if (s > 1) {
        m.st = W_;
        flatWall(m, w * .22f, w * .78f, 0, op - 1.6f, -.35f);
      }
    });
    MB m = mb();
    m.X = T.X * mTrans({x1 - ts, 0, 0}) * mYaw(PI / 4);
    m.st = roof;
    m.cyl({0, th - .1f, 0}, {0, th + ts * 1.1f, 0}, ts * 1.55f, .5f, 4, false);
    m.st = S(0x3a4246, M_METAL, .5f);
    m.cyl({0, th + ts, 0}, {0, th + ts + 1.2f, 0}, .5f, .5f, 8);
    m.cyl({0, th + ts + 1.2f, 0}, {0, th + ts * 2.2f, 0}, .2f, .03f, 6);
    if (fine) townSolid(h, 0, CURB + e), lumpSolid(T.X, {-a + 1, 0, -D * .6f}, {a - 1.5f, e + (H - e) * .5f, D * .6f}), lumpSolid(T.X, {x0, 0, -ts}, {x1, th, ts});
  }
  // station: one long low roof, a dark entrance, a square tower with a wide pyramid roof. th ts, tz (how far right of the middle the tower is)
  void townStation(const TownHouse &h, const TownLook &k, bool fine) {
    const TownFront T = townFront(h, k);
    const unsigned dark = k.ink("wall", 0x3c4044), pale = k.ink("trim", 0xb8b4a8);
    const float H = h.H, th = k.num("th", 17), ts = k.num("ts", 3.6f), tz = k.num("tz", 0);
    const Finish roof = S(k.ink("roofcol", 0xa8b0b0), M_METAL, .5f, 0, .3f), D = S(dark, M_METAL, .5f, 0, .1f), P = S(pale, M_PLAIN, .8f);
    townWalls(h, [&](MB &m, float w, int, vec3, vec3) {
      m.st = P;
      flatWall(m, 0, w, 0, H);
      m.st = D;
      flatWall(m, 0, w, 0, .9f, .05f);
      m.bbox({0, H - 1, 0}, {w, H, .3f}, 16);
      const int n = std::max(1, (int)(w / 5));
      if (w > 4)
        for (int i = 0; i < n; i++) {
          const float x = (i + .5f) * w / n;
          glassWall(m, x - 1.7f, x + 1.7f, 1, H - 1.3f, .1f, 3, 0, 3.4f, i + 4);
          m.st = D;
          m.bbox({i * w / n - .3f, 0, 0}, {i * w / n + .3f, H, .28f}, 16);
        }
    });
    townRoof(h, CURB + H, roof);
    const mat4 Q = T.X * mYaw(PI / 2);
    ridge(Q, -T.b, T.b, -(T.a - 7), 7, H, 2.6f, roof, D, 1.2f);  // over the front, along the street
    lump(T.X, {T.a - 1, 0, tz + ts + 1}, {T.a + 2.6f, H + 1.6f, tz + ts + 9}, D);
    {
      MB m = on(T.X, {T.a + 2.6f, 0, tz + ts + 9}, {1, 0, 0});
      m.st = S(0x7a3a28, M_BRICK, .9f, 0, .5f);
      flatWall(m, 2, 6, 3, H, .06f);
      glassWall(m, 1.4f, 6.6f, 0, 3, .1f, 2, 0, 3.4f, 3);
    }
    sides(T.X, {T.a - 2 * ts - 2, 0, tz - ts}, {T.a - 2, th, tz + ts}, [&](MB m, float w, int s) {
      m.st = D;
      flatWall(m, 0, w, 0, th * .84f);
      m.st = P;
      flatWall(m, 0, w, th * .84f, th);
      m.bbox({0, th * .55f, 0}, {.5f, th, .15f}, 16);
      m.bbox({w - .5f, th * .55f, 0}, {w, th, .15f}, 16);
      if (s != 1) lettering(m, k, w * .5f, th * .66f, w * .84f, .1f, .5f);
    });
    MB m = mb();
    m.X = T.X * mTrans({T.a - 2 - ts, 0, tz}) * mYaw(PI / 4);
    m.st = roof;
    m.cyl({0, th - .3f, 0}, {0, th + ts * .75f, 0}, (ts + 1) * 1.42f, .05f, 4, true);
    m.st = S(0xd0d4d4, M_METAL, .4f, 0, .5f);
    m.cyl({0, th + ts * .7f, 0}, {0, th + ts + 3, 0}, .07f, .05f, 6);
    if (fine) townSolid(h, 0, CURB + H), lumpSolid(T.X, {T.a - 2 * ts - 2, 0, tz - ts}, {T.a - 2, th, tz + ts}), lumpSolid(T.X, {T.a - 1, 0, tz + ts + 1}, {T.a + 2.6f, H, tz + ts + 9}, SF_METAL);
  }
  // theatre: brick box; the front has a long window high up, a glass canopy, a coloured door frame ("accent") and an upright sign with "sign" down it
  void townTheatre(const TownHouse &h, const TownLook &k, bool fine) {
    const TownFront T = townFront(h, k);
    const float H = h.H, b = T.b;
    const Finish W_ = townMat(k, k.ink("wall", 0x8a5038), "brick"), A = S(k.ink("accent", 0xd0281e), M_PLAIN, .5f), I = S(0x4a3a32, M_METAL, .5f);
    MB m = mb();
    float w = 1;
    townWalls(h, [&](MB &q, float ww, int e, vec3, vec3) {
      q.st = W_;
      flatWall(q, 0, ww, 0, H);
      q.st = I;
      q.bbox({0, H - .3f, -.3f}, {ww, H + .2f, .1f}, 0);
      if (e == h.main) m.X = q.X, w = ww;  // the front is the wall on the street, not the side of the box around it all: that stands in Richmond Street
    });
    townRoof(h, CURB + H, S(0x5e5850, M_ROOF, .9f));
    lump(T.X, {-T.a + 6, H - 1, -b * .5f}, {T.a * .1f, H + k.num("fly", 8), b * .5f}, W_);  // fly tower
    m.st = W_;
    m.bbox({0, 0, -1}, {w, H + .1f, .3f}, 16);
    m.st = I;
    m.bbox({w * .12f, H * .42f, .3f}, {w * .77f, H * .74f, .42f}, 16);
    glassWall(m, w * .125f, w * .765f, H * .44f, H * .72f, .5f, 3, H * .4f, H * .4f, 5);
    glassWall(m, w * .16f, w * .7f, H * .8f, H * .97f, .4f, 2, H * .8f, H * .4f, 6);
    glassWall(m, w * .02f, w * .25f, .1f, 3.4f, .42f, 3, 0, 3.4f, 7);
    m.st = A;
    m.bbox({w * .26f, 0, .3f}, {w * .44f, H * .5f, .9f}, 16);
    m.st = S(0x1a1a1c, M_PLAIN, .4f);
    m.bbox({w * .31f, 0, .9f}, {w * .39f, 2.5f, .96f}, 16);
    m.st = I;
    m.bbox({0, 3.9f, .3f}, {w * .78f, 4.1f, 3}, 16);
    for (float x = 1; x < w * .78f; x += 2.6f) m.cyl({x, 4.1f, 2.9f}, {x, 6, .4f}, .06f, .06f, 5, false);
    if (k.has("lobby")) {
      glassWall(m, w * .44f, w * .76f, .22f, 3.6f, .43f, 3, 0, 3.7f, 8);
      m.st = I;
      m.bbox({w * .27f, .05f, .91f}, {w * .43f, 3.5f, .98f}, 16);
      glassWall(m, w * .275f, w * .425f, .12f, 3.38f, 1, 3, 0, 3.5f, 9);
      if (fine)
        for (int i = 0; i <= 4; i++) {
          const float x = w * (.275f + i * .0375f);
          m.st = I;
          m.bbox({x - .044f, .12f, .99f}, {x + .044f, 3.38f, 1.09f}, 16);
          if (i < 4) m.bbox({x, .96f, 1}, {x + w * .0375f, 1.05f, 1.1f}, 16);
        }
    }
    if (k.sign.z > 0) {
      m.st = A;
      m.bbox({w * .8f - .25f, H * .42f, .3f}, {w * .8f + .25f, H * 1.0f, 2.1f}, 16);
      for (float s : {-1.f, 1.f}) {
        if (k.has("stack")) {
          MB q = acrossWall(m, w * .8f, H * .42f, s, false);
          const std::string title = k.get("sign");
          const float step = H * .51f / std::max<size_t>(1, title.size());
          for (size_t i = 0; i < title.size(); i++) typeSet(q, tType[0], title.substr(i, 1), -1.2f * s, H * .56f - step * (i + .5f), .28f, step, k.ink("signcol", 0xffffff), .32f);
          if (fine && k.has("subline")) shopName(q, k.get("subline"), 0, -1.2f * s, H * .027f, .28f, 1.53f, .38f, 0xffffff, .26f);
        } else {
          MB q = acrossWall(m, w * .8f, H * .48f, s, true);
          decal(q, {0, 1.2f * s - .75f, .27f}, {H * .5f, 0, 0}, {0, 1.5f, 0}, k.sign, .5f, {1, 1, 1});
        }
      }
    }
    if (fine) townSolid(h, 0, CURB + H);
  }
  // shell: a stage under half a barrel that opens to the front, low wings of banded brick, round corners
  void townShell(const TownHouse &h, const TownLook &k, bool fine) {
    const TownFront T = townFront(h, k);
    const float R = k.num("r", 11), L = std::min(T.a * 1.7f, 14.f), y0 = 1.2f, H = h.H;
    const Finish W_ = townMat(k, k.ink("wall", 0xcfae68), "brick"), C = S(k.ink("roofcol", 0x5a4632), M_METAL, .7f, 0, .1f), I = S(0xb8a488, M_PLAIN, .9f), B_ = S(0x8a4a2c, M_BRICK, .9f, 0, .5f);
    const float x1 = T.a;
    for (float s : {-1.f, 1.f}) {
      const float z0 = s > 0 ? R * .9f : -T.b, z1 = s > 0 ? T.b : -R * .9f;
      sides(T.X, {-T.a + 1, 0, z0}, {x1 - 3.5f, H, z1}, [&](MB m, float w, int) {
        m.st = W_;
        flatWall(m, 0, w, 0, H);
        m.st = B_;
        for (float y : {1.f, H * .55f, H - .6f}) m.bbox({0, y, 0}, {w, y + .3f, .05f}, 16);
        glassWall(m, w * .15f, w * .85f, H * .62f, H * .85f, .08f, 2, 0, 3, 3);
      });
      lump(T.X, {-T.a + .6f, H, z0 - .4f}, {x1 - 3, H + .35f, z1 + .4f}, S(0x4a7a5c, M_METAL, .6f));
      if (fine) lumpSolid(T.X, {-T.a + 1, 0, z0}, {x1 - 3.5f, H, z1});
      MB m = mb();
      m.X = T.X;
      const vec3 c{x1 - 3.2f, 0, s * (R + 1.2f)};
      m.st = W_;
      m.cyl(c, c + vec3{0, H + 1, 0}, 3.2f, 3.2f, 18, true);
      m.st = B_;
      for (float y : {1.f, H * .6f, H + .3f}) m.cyl(c + vec3{0, y, 0}, c + vec3{0, y + .35f, 0}, 3.27f, 3.27f, 18, false);
      if (fine) {
        const vec3 q = T.at(c.x, 0, c.z);
        solid(SOL_CYL, {q.x, 0, q.z}, {3.2f, 0, 3.2f}, 0, 0, H + 1, H + 1, SF_BRICK);
      }
    }
    lump(T.X, {x1 - L, 0, -R}, {x1 - 1, y0, R}, S(0xb0a488, M_STONE, .85f, 0, .5f));
    if (fine) lumpSolid(T.X, {x1 - L, 0, -R}, {x1 - 1, y0, R}, SF_WOOD), lumpSolid(T.X, {x1 - L - .5f, 0, -R}, {x1 - L + .6f, R, R});
    MB m = mb();
    m.X = T.X;
    const int N = 18, K = 5;
    auto p = [&](int i, int j, float o) {  // j: 0 at the mouth, K at the back, where it is lower
      const float t = PI * i / N, d = (float)j / K, r = (R + o) * (1 - .42f * d * d);
      return vec3{x1 - 1 - L * d, y0 + r * sinf(t) * 1.05f, -r * cosf(t)};
    };
    for (int j = 0; j < K; j++)
      for (int i = 0; i < N; i++) {
        m.st = C;
        m.quad(p(i, j, .7f), p(i, j + 1, .7f), p(i + 1, j + 1, .7f), p(i + 1, j, .7f));
        m.st = I;
        m.quad(p(i + 1, j, 0), p(i + 1, j + 1, 0), p(i, j + 1, 0), p(i, j, 0));
      }
    for (int i = 0; i < N; i++) {
      m.st = C;  // thick rim
      const vec3 f{.7f, 0, 0};
      m.quad(p(i, 0, 1.3f) + f, p(i + 1, 0, 1.3f) + f, p(i + 1, 0, -.1f) + f, p(i, 0, -.1f) + f);
      m.quad(p(i, 0, 1.3f) + f, p(i, 0, 1.3f) - f, p(i + 1, 0, 1.3f) - f, p(i + 1, 0, 1.3f) + f);
      m.quad(p(i + 1, 0, -.1f) + f, p(i + 1, 0, -.1f) - f, p(i, 0, -.1f) - f, p(i, 0, -.1f) + f);
      m.st = I;
      const vec3 c{x1 - 1 - L, y0, 0};
      m.quad(c, p(i + 1, K, 0), p(i, K, 0), p(i, K, 0));
      m.st = C;  // the outside of the back wall stands off from the inside, or the two shine through each other
      const vec3 e{-.35f, 0, 0};
      m.quad(c + e, p(i, K, .7f) + e, p(i + 1, K, .7f) + e, p(i + 1, K, .7f) + e);
      m.quad(p(i, K, .7f), p(i + 1, K, .7f), p(i + 1, K, .7f) + e, p(i, K, .7f) + e);
      m.quad(p(i + 1, K, .7f), p(i, K, .7f), p(i, K, .7f) + e, p(i + 1, K, .7f) + e);
    }
  }
  // How blocks of flats, offices and schools nobody described usually look.
  static const TownLook *townUsual(const TownHouse &h) {
    static const std::vector<TownLook> flats = lookList({
        "facade=grid|style=2|bal=1|mat=plain|wall=d2d0ca|slab=e4e2dc|rail=c4c8ca|parapet=.5|G=0",
        "facade=grid|style=2|bal=1|mat=brick|wall=74584a|slab=c4bfb4|rail=5c5048|parapet=.5|G=0",
        "facade=grid|style=2|bal=1|mat=brick|wall=b4a688|slab=d4cebf|rail=a49c8c|parapet=.5|G=0",
        "facade=grid|style=2|bal=1|mat=brick|wall=84503e|slab=ccc6ba|rail=8a8a88|parapet=.5|G=0",
        "facade=bands|glass=2|sp=.5|bal=2|mat=plain|wall=c8c6c0|slab=dcdad4|rail=d0d0cc|parapet=.4|G=3.6",
        "facade=bands|glass=3|sp=.42|bal=1|mat=plain|wall=a4a19a|slab=c8c6c0|rail=8c9498|parapet=.4|pier=7|pw=.9|pd=.2|trim=b8b4ac|G=4",
        "facade=bands|glass=2|sp=.34|bal=1|mat=plain|wall=8a8e92|slab=dcdcd8|rail=9ab0b8|parapet=.4|pier=6|pw=1.4|pd=.25|trim=d8d8d4|G=4.4",
    }), low = lookList({
        "facade=grid|style=2|bal=1|bald=1.1|mat=brick|wall=b4a688|slab=d4cebf|rail=8c8478|parapet=.4|G=0",
        "facade=grid|style=2|bal=1|bald=1.1|mat=brick|wall=84503e|slab=d4cebf|rail=5c5854|parapet=.4|G=0",
        "facade=grid|style=0|mat=brick|wall=b8aa8c|parapet=.7|G=0|cornice=.2|trim=c8bea8",
        "facade=grid|style=0|mat=brick|wall=7c4a3a|parapet=.7|G=0|cornice=.2|trim=c8bea8",
        "facade=grid|style=2|bal=1|bald=1.1|mat=brick|wall=7a6050|slab=d4cebf|rail=c8c8c4|parapet=.4|G=0",
    }), office = lookList({
        "facade=bands|glass=3|sp=.5|mat=metal|wall=d8dcde|out=.2|G=4.6",
        "facade=bands|glass=1|sp=.52|mat=brick|wall=7c4e3e|out=.2|G=4.6",
        "facade=piers|glass=3|sp=.36|mat=stone|wall=b4ac9c|span=8a8478|pier=3.2|pw=1|pd=.45|G=4.8",
        "facade=bands|glass=3|sp=.56|mat=stone|wall=a8a294|out=.35|G=4.6",
        "facade=curtain|glass=4|wall=5c6c64|G=4.6|parapet=.4",
        "facade=curtain|glass=5|wall=54687c|G=4.6|parapet=.4",
        "facade=bands|glass=2|sp=.5|mat=brick|wall=b4a688|out=.15|G=4.4",
        "facade=grid|style=1|mat=stone|wall=b8ae9c|cornice=.4|G=4.8|base=stone",
    }), school = lookList({
        "facade=bands|glass=2|sp=.5|mat=brick|wall=7e4a3a|out=.12|parapet=.6|G=0|trim=c8c4b8",
        "facade=bands|glass=2|sp=.55|mat=brick|wall=b4a688|out=.12|parapet=.6|G=0|trim=c8c4b8",
        "facade=grid|style=1|mat=brick|wall=8a5442|parapet=.8|G=0|trim=c8bea8|cornice=.25",
        "facade=bands|glass=3|sp=.6|mat=stone|wall=a8a498|out=.2|parapet=.6|G=0",
    });
    const auto &l = h.kind == TB_FLATS ? h.floors < 6 ? low : flats : h.kind == TB_OFFICE ? office : school;
    if (h.kind != TB_FLATS && h.kind != TB_OFFICE && !(h.kind == TB_CIVIC && h.H > 5)) return nullptr;
    return &l[(h.seed * 5 + h.seed / 7) % l.size()];
  }
  static std::vector<TownLook> lookList(std::initializer_list<const char *> l) {
    std::vector<TownLook> o;
    for (std::string s : l) {
      std::replace(s.begin(), s.end(), '|', '\n');
      o.emplace_back(s + "\n");
    }
    return o;
  }
  static bool oldCottage(const TownHouse &h, const TownFront &T) { return h.seed % 97 < 10 && T.b > 3.2f; }  // of the twenties: one storey under a pyramid with a dormer, porch along the front
  // What chance gives a house of the old streets. r: as it stands afterwards, for the rest.
  struct OldHouse {
    Rng r;
    bool cottage, brick, buff;
    unsigned wall, trim, gab;
    Finish roof;
    int floors;
    float side;  // where its door is, 1: right end of the front as seen from the street, -1: left end
    float door(float w) const {
      const int n = std::max(1, (int)(w / 2.5f));
      return ((side > 0 ? n - 1 : 0) + .5f) * w / n;
    }
  };
  static OldHouse oldHouse(const TownHouse &h, const TownLook &k) {
    Rng r(h.seed * 13 + 3);
    const TownFront T = townFront(h, TownLook(), true);
    const bool cottage = oldCottage(h, T);
    const bool brick = cottage || (k.has("mat") ? k.is("mat", "brick") : r.chance(.74f)), buff = r.chance(h.p[0].y < -1000 ? .55f : .8f) && !cottage, small = h.p.size() && T.a * T.b * 4 < 85;
    const unsigned wall = k.ink("wall", brick ? buff ? gTown.shade("pal_brick", r.i(97), {0xb8a884, 0xc0b08c, 0xaca07e}) : gTown.shade("pal_red", r.i(97), {0x84483a, 0x7a4436, 0x92564a})
                                               : gTown.shade("pal_siding", r.i(97), {0xdcdad4, 0x8c9ca8, 0x8a9684, 0xccc4a4, 0x6c7c8a, 0xb4a894, 0xa86a5a}));
    static const unsigned trims[] = {0xecebe4, 0xecebe4, 0xe4dfcc, 0x3a4a3e, 0x4c3a30, 0xecebe4};
    const unsigned trim = trims[r.i(6)], gab = r.chance(.5f) ? wall : gTown.shade("pal_siding", r.i(97), {0xdcdad4, 0x8c9ca8, 0x8a9684, 0xccc4a4});
    const Finish roof = houseRoof(h, r.r(0, 1));
    const int floors = cottage || (small && r.chance(.5f)) ? 1 : std::max(1, std::min(3, h.floors));
    const float side = r.chance(.5f) ? 1.f : -1.f;
    return {r, cottage, brick, buff, wall, trim, gab, roof, floors, side};
  }
  // A house of the old streets: brick, tall narrow windows, a steep gable or a hipped roof with a small gable, a porch along the front.
  void townOldHouse(const TownHouse &h, const TownLook &k, bool fine) {
    const OldHouse q = oldHouse(h, k);
    Rng r = q.r;
    const TownFront T = townFront(h, TownLook(), true);
    const bool cottage = q.cottage, brick = q.brick, buff = q.buff;
    const unsigned wall = q.wall, trim = q.trim, gab = q.gab;
    static const unsigned doors[] = {0x6e2620, 0x24384e, 0x2a4434, 0x33271f, 0xd8d4c6};
    const Finish W_ = brick ? S(wall, M_BRICK, .9f, 0, .5f) : siding(wall), trimF = S(trim, M_PLAIN, .6f), roof = q.roof, sill = S(buff || !brick ? 0xb0a890 : 0xb8ac90, M_STONE, .85f, 0, 1);
    const int floors = q.floors;
    const float b0 = .55f, F = 3.05f, H = b0 + floors * F;
    const float side = q.side;
    townWalls(h, [&](MB &m, float w, int e, vec3 o, vec3 rr) {
      const bool front = e == h.main;
      m.st = S(0x8c8a82, M_STONE, .9f, 0, .4f);
      if (fine) flatWall(m, 0, w, 0, b0, .05f);
      m.st = W_;
      flatWall(m, 0, w, 0, H);
      if (w < 2.2f) return;
      const int n = std::max(1, (int)(w / (front ? 2.5f : 3.6f)));
      const int door = front ? side > 0 ? n - 1 : 0 : -1;
      for (int f = 0; f < floors; f++)
        for (int i = 0; i < n; i++) {
          const float x = (i + .5f) * w / n, y = b0 + f * F + .75f;
          if (!f && i == door) {
            m.st = trimF;
            m.bbox({x - .68f, b0, 0}, {x + .68f, b0 + 2.75f, .12f}, 20);
            m.st = S(doors[r.i(5)], M_PLAIN, .45f);
            m.bbox({x - .48f, b0, .12f}, {x + .48f, b0 + 2.1f, fine ? .16f : .3f}, 20);
            m.st = S(0xffffff, M_WINDOW, .1f);
            m.quadUV({x - .48f, b0 + 2.2f, .17f}, {x + .48f, b0 + 2.2f, .17f}, {x + .48f, b0 + 2.6f, .17f}, {x - .48f, b0 + 2.6f, .17f}, {h.seed * 3.1f + 1, 2, h.seed * 3.1f + 2, 2.4f});
            continue;
          }
          const bool wide = front && !f && n > 1;  // the parlour window
          const float ww = wide ? 1.5f : .92f, wh = 1.75f, a = x - ww * .5f, b = x + ww * .5f;
          if (fine) {
            if (brick) {
              m.st = sill;
              m.bbox({a - .12f, y - .16f, 0}, {b + .12f, y, .15f}, 16);
              m.st = S(buff ? wall : 0xb0a080, M_BRICK, .9f, 0, .5f);
              m.bbox({a - .12f, y + wh, 0}, {b + .12f, y + wh + .24f, .05f}, 16);
            }
            m.st = trimF;
            const float t = brick ? .07f : .13f;
            m.bbox({a - t, y, 0}, {a, y + wh, .1f}, 28);  // boards, bars and glass keep 4 cm apart: closer, and they flicker from across the street
            m.bbox({b, y, 0}, {b + t, y + wh, .1f}, 28);
            m.bbox({a - t, y + wh, 0}, {b + t, y + wh + t, .1f}, 16);
            if (!brick) m.bbox({a - t, y - t, 0}, {b + t, y, .1f}, 16);
            m.bbox({a, y + wh * .5f - .03f, 0}, {b, y + wh * .5f + .03f, .086f}, 19);
            if (wide) m.bbox({x - .03f, y, 0}, {x + .03f, y + wh, .09f}, 28);
          }
          m.st = S(0xffffff, M_WINDOW, .1f);
          const float u = (i + e * 5 + h.seed % 97 * 7) * 3.1f + (3.1f - ww) * .5f, v = f * 3 + .8f;
          m.quadUV({a, y, .045f}, {b, y, .045f}, {b, y + wh, .045f}, {a, y + wh, .045f}, {u, v, u + ww, v + wh});
        }
    });
    // ---- the roof
    const int form = r.i(10);  // 0..4 gable to the street, 5..6 gables at the sides, 7..9 hipped with a gable in front
    const float A = T.a, B = T.b, up = H;
    const Finish G_ = gab == wall ? W_ : siding(gab);
    auto rake = [&](const mat4 &X, float x, float b, float y, float rise, float ov) {  // painted boards along the slope, a window under the ridge
      MB m = on(X, {x, 0, b}, {1, 0, 0});
      m.st = trimF;
      const float e = y - ov * rise / b;
      for (float s : {-1.f, 1.f}) {
        const vec3 p{b + s * (b + ov), e - .12f, ov * .5f}, q{b, y + rise - .12f, ov * .5f};
        const vec3 h_{0, .26f, 0};
        if (s < 0)
          m.quad(p - h_, q - h_, q + h_, p + h_);
        else
          m.quad(q - h_, p - h_, p + h_, q + h_);
      }
      if (rise < 1.6f) return;
      const float ww = std::min(.8f, b * .3f), y0 = y + rise * .18f, y1 = y0 + std::min(1.3f, rise * .42f);
      if (fine) m.bbox({b - ww * .5f - .1f, y0 - .1f, 0}, {b + ww * .5f + .1f, y1 + .1f, .05f}, 16);
      m.st = S(0xffffff, M_WINDOW, .1f);
      m.quadUV({b - ww * .5f, y0, .08f}, {b + ww * .5f, y0, .08f}, {b + ww * .5f, y1, .08f}, {b - ww * .5f, y1, .08f}, {h.seed * 3.1f + 1, 1, h.seed * 3.1f + 1 + ww, 1 + y1 - y0});
    };
    const float pitch = r.r(.85f, 1.1f);
    townSpare(h, {{0, 0}, {1, 0}, A, B}, CURB + up, tarred(roof));
    if (cottage) {
      const TownBox bx = townRoom(h.p);
      const float rise = std::min(4.4f, bx.b * .8f), d = 1.2f, y = up + std::min(rise - .5f, 1.9f);  // d: how far the dormer stands back
      townGable(bx, CURB + up, rise, .6f, roof, G_, true);
      if (A > 3.2f && rise > 2) {
        lump(T.X, {0, up + .1f, -.9f}, {A - d, y, .9f}, siding(gab == wall ? 0xdcdad4 : gab), 12);
        ridge(T.X, 0, A - d, 0, .9f, y, .5f, roof, siding(gab == wall ? 0xdcdad4 : gab), .25f);
        MB m = on(T.X, {A - d, 0, .9f}, {1, 0, 0});
        m.st = S(0xffffff, M_WINDOW, .1f);
        m.quadUV({.3f, y - .85f, .05f}, {1.5f, y - .85f, .05f}, {1.5f, y - .1f, .05f}, {.3f, y - .1f, .05f}, {h.seed * 3.1f + 1, 1, h.seed * 3.1f + 2.2f, 1.75f});
      }
    } else if (form < 5 && B < 7.5f) {
      const float rise = std::min(5.f, B * pitch);
      ridge(T.X, -A, A, 0, B, up, rise, roof, G_, .45f);
      rake(T.X, A, B, up, rise, .45f);
    } else if (form < 7 && A < 7.5f) {
      const mat4 Q = T.X * mYaw(PI / 2);
      const float rise = std::min(4.6f, A * pitch * .8f), g = std::min(B * .42f, 2.4f);
      ridge(Q, -B, B, 0, A, up, rise, roof, G_, .45f);
      rake(Q, B, A, up, rise, .45f);
      const mat4 D = T.X * mTrans({0, 0, -side * (B - g - .4f) * .6f});  // the small gable of an Ontario cottage
      ridge(D, 0, A + .05f, 0, g, up, g * 1.15f, roof, G_, .3f);
      rake(D, A + .05f, g, up, g * 1.15f, .3f);
    } else {
      const TownBox bx = townRoom(h.p);
      const float rise = std::min(4.8f, bx.b * .85f), g = std::min(B * .5f, 2.7f);
      townGable(bx, CURB + up, rise, .5f, roof, G_, true);
      const mat4 D = T.X * mTrans({0, 0, -side * (B - g)});
      ridge(D, 0, A + .3f, 0, g, up, g * 1.05f, roof, G_, .35f);
      rake(D, A + .3f, g, up, g * 1.05f, .35f);
      if (fine && brick) lump(D, {A - .2f, 0, -g + .1f}, {A + .28f, up + .05f, g - .1f}, W_);
    }
    // ---- the porch, where there is room for one in front
    vec4 porch{0, 0, 0, 0};  // from, to, how deep, and where its steps are
    bool room = (r.chance(.8f) || cottage) && B > 2.4f;
    for (float z : {-.8f, 0.f, .8f}) {
      const vec3 q = T.at(A + 2.7f, 0, z * B);
      const TownClass c = gTown.at(q.x, q.z);
      room &= c == TC_YARD || c == TC_GRASS || c == TC_PAVED;
    }
    const vec2 fa = h.p[h.main % h.p.size()], fb = h.p[(h.main + 1) % h.p.size()];
    const vec3 mid = T.at(A, 0, 0);
    if (fabsf(dot(vec2{mid.x, mid.z} - (fa + fb) * .5f, vec2{T.X.m[0], T.X.m[2]})) > .8f) room = false;  // the front stands back from the rest
    if (room) {
      const float D = 2.1f, y = b0 - .05f, top = b0 + (floors > 1 ? 2.6f : 2.42f);  // clear of the eaves
      const bool full = r.chance(.6f) || cottage;
      const float z0 = full ? -B + .1f : side > 0 ? -B + .1f : 0, z1 = full ? B - .1f : side > 0 ? 0 : B - .1f;
      MB m = mb();
      m.X = T.X;
      m.st = S(0x7c766c, M_PLY, .8f);
      m.bbox({A, y - .12f, z0}, {A + D, y, z1}, 1);
      m.st = S(0x8c8a82, M_STONE, .9f, 0, .4f);
      m.bbox({A, -1.2f, z0 + .1f}, {A + D - .12f, y - .1f, z1 - .1f}, 1);
      m.st = trimF;
      m.bbox({A, top, z0 - .1f}, {A + D + .1f, top + .28f, z1 + .1f}, 1);
      m.st = roof;
      const float hi = std::min(top + 1.05f, b0 + F + .55f);
      slope(m, {A + D + .3f, top + .26f, z1 + .3f}, {A + D + .3f, top + .26f, z0 - .3f}, {A - .02f, hi, z0 - .1f}, {A - .02f, hi, z1 + .1f});
      m.quad({A + D + .3f, top + .26f, z0 - .3f}, {A, top + .26f, z0 - .3f}, {A, hi, z0 - .1f}, {A, hi, z0 - .1f});
      m.quad({A, top + .26f, z1 + .3f}, {A + D + .3f, top + .26f, z1 + .3f}, {A, hi, z1 + .1f}, {A, hi, z1 + .1f});
      const int n = std::max(1, (int)roundf((z1 - z0) / 2.4f));
      const bool stout = r.chance(.4f) || cottage;  // brick piers under short posts
      const float dz = side > 0 ? z0 + 1.1f : z1 - 1.1f;  // where the steps are: in line with the door
      porch = {z0, z1, D, dz};
      for (int i = 0; i <= n; i++) {
        const float z = clampf(lerp(z0, z1, (float)i / n), z0 + .15f, z1 - .15f);
        if (stout) {
          m.st = W_;
          m.bbox({A + D - .42f, y, z - .2f}, {A + D - .02f, y + 1.1f, z + .2f}, 4);
        }
        m.st = trimF;
        m.bbox({A + D - .3f, y + (stout ? 1.1f : 0), z - .08f}, {A + D - .14f, top, z + .08f}, 12);
      }
      if (fine) {
        m.st = trimF;
        for (float yy : {.25f, .85f})
          for (int i = 0; i < n; i++) {
            const float q0 = lerp(z0, z1, (float)i / n), q1 = lerp(z0, z1, (i + 1.f) / n);
            if (dz > q0 && dz < q1) continue;
            m.bbox({A + D - .25f, y + yy, q0}, {A + D - .19f, y + yy + .07f, q1}, 0);
          }
        m.st = S(0xa09c92, M_STONE, .85f, 0, 1);
        for (int i = 0; i < 2; i++) m.bbox({A + D, -1.2f, dz - .8f}, {A + D + .35f * (2 - i), y * (i + 1) / 3, dz + .8f}, 5);
        lumpSolid(T.X, {A, 0, z0}, {A + D, y, z1}, SF_WOOD);
        lumpSolid(T.X, {A + D, 0, dz - .8f}, {A + D + .35f, y * .5f, dz + .8f}, SF_CONCRETE);
      }
    }
    if (fine) {  // what to plant: along the porch, and along the wall where there is none
      const vec3 o = T.at(A, 0, 0), x = T.at(A + 1, 0, 0), l = T.at(A, 0, 1);
      const vec2 out = vec2{x.x, x.z} - vec2{o.x, o.z}, z{l.x - o.x, l.z - o.z}, a = h.p[(h.main + 1) % h.p.size()], b = h.p[h.main % h.p.size()], c{o.x, o.z};
      const float w = len(b - a);
      const vec2 u = (b - a) * (1 / std::max(.1f, w));
      const int n = std::max(1, (int)(w / 2.5f));
      const float dx = ((side > 0 ? n - 1 : 0) + .5f) * w / n;
      if (room) {
        const vec2 p = c + out * porch.z + z * porch.x, q_ = c + out * porch.z + z * porch.y;
        const bool turn = dot(q_ - p, u) < 0;
        const float L = len(q_ - p), s = turn ? porch.y - porch.w : porch.w - porch.x;
        bed.push_back({&h, turn ? q_ : p, turn ? p : q_, out, 0, L, {{s - 1.05f, s + 1.05f}}});
      } else if (w > 2.4f)
        bed.push_back({&h, a, b, {-u.y, u.x}, .1f, w - .1f, {{dx - 1, dx + 1}}});
    }
    if (fine) {
      townSolid(h, 0, CURB + H + std::min(A, B) * .35f);
      if (r.chance(.65f)) {
        MB m = mb();
        m.X = T.X;
        m.st = S(buff && brick ? wall : 0x7e4a3a, M_BRICK, .9f, 0, .6f);
        const float z = (B - .1f) * side, x = -A * .3f;
        m.bbox({x - .32f, H - 1, z - .32f}, {x + .32f, H + std::min(A, B) * .8f + .7f, z + .32f}, 4);
      }
    }
  }
  bool townKnown(const TownHouse &h, bool fine) {  // false: it looks like others of its kind
    const TownLook &k = gTown.looks[h.look];
    const std::string t = k.get("type");
    if (const auto *d = airDome(h)) return townDome(h, *d, fine), true;
    if (isChurch(h)) return townChurch(h, k, fine), true;
    if (otherFaith(h)) return townPrayerHall(h, fine), true;
    if (h.kind == TB_HOUSE && h.old() && !k.has("facade")) return townOldHouse(h, k, fine), true;
    if (t == "arena") return townArena(h, k, fine), true;
    if (t == "market") return townMarket(h, k, fine), true;
    if (t == "station") return townStation(h, k, fine), true;
    if (t == "theatre") return townTheatre(h, k, fine), true;
    if (t == "shell") return townShell(h, k, fine), true;
    if (k.has("facade") || h.y0 > 0) return townVolume(h, k, fine), true;
    if (const TownLook *q = townUsual(h)) {
      if (!k.has("wall")) return townVolume(h, *q, fine), true;
      TownLook m = *q;  // the walls somebody mapped
      for (auto &e : m.kv)
        for (auto &o : k.kv)
          if (e.first == o.first) e.second = o.second;
      return townVolume(h, m, fine), true;
    }
    return false;
  }
  // Halls one can walk into: things of type "hall" in a city's file. m: middle of the door on the wall of a building that has "open", face: out of it (the baker sets both square to the wall).
  // rooms: what is inside, see townHall(). depth, left, right (as one comes in, from the door), front and top (the opening), gap (the way through its middle, glass on both sides if the
  // opening is wider), high (of the storey), title.
  //   wards() lists them, townOpen() cuts the openings of a building and makes its walls hollow, hallShell() makes floor, ceiling, walls and light, townHall() furnishes.
  // A house of another builder than townVolume() calls townOpen() after its walls and begins its townSolid() at the height that returns.
  struct Ward {
    vec2 door, in, side;
    float N, L, R, front, up, top, gap, H;  // up: height of the floor above sea
    std::string rooms, title;
    bool er;  // hospitals: an emergency room, else a lobby. What follows is laid out once, for the walls and for the people
    std::vector<vec3> chair, staff;  // x: further in, y: which way, 0 in, turning right, z: to the right
    std::vector<float> bay;          // middles, along the far wall
    float gate = 0;                  // the way through to the bays
    float wake() const {  // the bay across from it, from where one walks straight out
      float b = 1e9f;
      for (float z : bay)
        if (fabsf(z - gate) < fabsf(b - gate)) b = z;
      return b;
    }
    vec2 at(float x, float z) const { return door + in * x + side * z; }
    float yaw() const { return atan2f(in.y, in.x); }
    vec3 floor(float x, float z) const {
      const vec2 q = at(x, z);
      return {q.x, up + CURB, q.y};
    }
  };
  static constexpr float WARD_P = 14;  // wall between waiting room and bays
  static const std::vector<Ward> &wards() {
    static const std::vector<Ward> all = [] {
      std::vector<Ward> o;
      for (auto &q : gTown.thing) {
        const TownLook &k = gTown.looks[q.look];
        if (!k.is("type", "hall")) continue;
        Ward w;
        w.door = q.p;
        w.in = {-cosf(q.yaw), -sinf(q.yaw)};
        w.side = {-w.in.y, w.in.x};
        w.N = k.num("depth", 28), w.L = k.num("left", 12), w.R = k.num("right", 12), w.front = k.num("front", 9), w.up = k.num("up", 0);
        w.top = k.num("top", 2.95f), w.gap = std::min(k.num("gap", 3), w.front), w.H = k.num("high", 3.6f);
        w.rooms = k.get("rooms");
        w.er = w.rooms == "er";
        w.title = k.get("title", "HOSPITAL");
        if (w.er) {
          w.gate = w.R - 3;
          for (float x : {3.f, 6.6f})
            for (float z = -w.L + 1.6f; z < -3.4f; z += .68f) w.chair.push_back({x, PI, z}), w.chair.push_back({x + .75f, 0, z});
          w.staff = {{12.7f, PI, -3.6f}, {12.7f, PI, .6f}, {21, PI, -2}, {w.N - 4.4f, .3f, -w.L + 5}};
          const int n = (int)((w.L + w.R) / 3.1f);
          for (int i = 0; i < n; i++) w.bay.push_back(-w.L + (w.L + w.R) * (i + .5f) / n);
        } else if (w.rooms == "lobby") {
          for (float x = 3; x < 6; x += 1.9f)
            for (float z = w.R - 4.2f; z < w.R - .9f; z += .68f) w.chair.push_back({x, x < 4 ? 0 : PI, z});
          w.staff = {{10.2f, PI, (w.R - w.L) * .5f + 1}};
          if (w.N > 26) w.staff.push_back({16.5f, -PI * .5f, w.R - .7f});
        }
        else if (w.rooms == "casino") {
          for (auto &q : casinoSpots()) {
            const float u = cosf(q.face), v = sinf(q.face);
            if (q.game == CG_CARDS || q.game == CG_WHEEL) w.staff.push_back({q.x - u * .75f, q.face, q.z - v * .75f});
            if (q.game == CG_SLOT) w.chair.push_back({q.x + u * .95f, q.face + PI, q.z + v * .95f});
          }
          w.staff.push_back({4.8f, PI, -6}), w.staff.push_back({w.N - 1, PI, 0});
          for (float s : {-1.f, 1.f}) w.staff.push_back({15 + s * 1.75f, s < 0 ? PI : 0, 7.2f});  // behind the bar
        }
        o.push_back(w);
      }
      return o;
    }();
    return all;
  }
  static const Ward *wardAt(vec3 p) {  // the hall he is in
    if (gTown.on)
      for (auto &w : wards()) {
        const vec2 d = vec2{p.x, p.z} - w.door;
        if (const float x = dot(d, w.in), z = dot(d, w.side); x > 0 && x < w.N && z > -w.L && z < w.R && p.y > w.up - 1 && p.y < w.up + w.H + 1) return &w;
      }
    return nullptr;
  }
  static bool wardOut(vec3 p, vec3 &to) {  // the next step of the way out of the hall he stands in
    if (gTown.on)
      for (auto &w : wards()) {
        const vec2 d = vec2{p.x, p.z} - w.door;
        const float x = dot(d, w.in), z = dot(d, w.side);
        if (x < -9 || (x < 0 && fabsf(z) > 3) || x > w.N || z < -w.L || z > w.R || fabsf(p.y - w.up) > 2) continue;
        // round the end of the desk that stands across the hall
        const float c = (w.R - w.L) * .5f, desk = w.er ? 11.35f : w.rooms == "lobby" ? 8.8f : 1e9f, lane = w.er ? w.gate : fabsf(c - 3.6f) < fabsf(c + 3.6f) ? c - 3.6f : c + 3.6f;
        if (w.rooms == "casino" && x > w.N - 1.8f)  // from behind the cashier's cage
          to = fabsf(z) < 3.6f ? w.floor(w.N - .7f, z < 0 ? -4.2f : 4.2f) : w.floor(w.N - 3.4f, z < 0 ? -4.2f : 4.2f);
        else if (w.er && x > WARD_P - .6f)
          to = fabsf(z - w.gate) > .8f && x < 18 ? w.floor(WARD_P + 1.6f, w.gate) : fabsf(z - w.gate) > .8f ? w.floor(x, w.gate) : w.floor(WARD_P - 2, w.gate);
        else if (x > desk)
          to = fabsf(z - lane) > .6f ? w.floor(std::max(x, desk + 1.3f), lane) : w.floor(desk - 1.5f, lane);
        else
          to = x > 2.2f && fabsf(z) > .6f && x < desk - .7f ? w.floor(x, 0) : x > 2.2f && fabsf(z) > .6f ? w.floor(desk - 1.5f, z) : w.floor(-12, 0);
        return true;
      }
    return gTown.on && homeOut(p, to);
  }
  static bool wardOn(const TownHouse &h, const Ward &w, int e, float *x) {  // its door is in this wall. x: how far along
    const vec2 a = h.p[(e + 1) % h.p.size()], d = h.p[e] - a;
    const float l = len(d);
    if (l < 3 || fabsf(w.up - h.base) > .3f) return false;
    *x = dot(w.door - a, d) / l;
    return *x > 1 && *x < l - 1 && fabsf(cross2(d, w.door - a)) / l < .3f;
  }
  // The openings of a building, its ground floor hollow with walls one bumps into, and the rooms. from: where the mesh of the walls begins.
  // Returns how high that floor is: solid from there up. 0: it has no hall.
  float townOpen(const TownHouse &h, const Mark &from) {
    float H = 0;
    for (size_t e = 0; e < h.p.size(); e++)
      for (auto &q : wards())
        if (float x; wardOn(h, q, (int)e, &x)) H = std::max(H, q.H);
    if (H <= 0) return 0;
    std::vector<const Ward *> here;
    townWalls(h, [&](MB &m, float w, int e, vec3 o, vec3 r) {
      std::vector<vec2> gap;
      for (auto &q : wards()) {
        float x;
        if (!wardOn(h, q, e, &x)) continue;
        here.push_back(&q);
        const float a = x - q.front * .5f, b = x + q.front * .5f, top = q.top;
        gap.push_back({a, b});
        const vec3 n = cross(r, vec3{0, 1, 0});
        const std::vector<vec2> rim{{a, 0}, {b, 0}, {b, top}, {a, top}};
        holeCut(mesh, from.i, o, r, n, rim, nullptr);
        holeCut(glass, from.gi, o, r, n, rim, nullptr);
        m = facade(o, r, n);
        const Finish F = S(0xc8ccce, M_METAL, .4f, 0, .4f);
        m.st = F;
        m.bbox({a - .12f, 0, -.4f}, {a + .05f, top, .34f});
        m.bbox({b - .05f, 0, -.4f}, {b + .12f, top, .34f});
        m.bbox({a, top - .12f, -.4f}, {b, top + .05f, .34f});
        const float g0 = x - q.gap * .5f, g1 = x + q.gap * .5f;
        for (vec2 u : {vec2{a, g0}, vec2{g1, b}}) {  // fixed panes on both sides, the sliding ones stand open in front of them
          if (u.y - u.x < .1f) continue;
          const int k = std::max(1, (int)roundf((u.y - u.x) / 1.5f));
          for (int i = 0; i <= k; i++) {
            const float c = lerp(u.x, u.y, (float)i / k);
            m.bbox({c - .04f, 0, -.1f}, {c + .04f, top - .1f, .06f});
          }
          m.bbox({u.x, .02f, -.1f}, {u.y, .16f, .06f});
          MB p(&glass);
          p.X = m.X;
          p.st = S(0x8c9c9c, M_PANE, .06f);
          p.quad({u.x, .1f, -.02f}, {u.y, .1f, -.02f}, {u.y, top - .1f, -.02f}, {u.x, top - .1f, -.02f});
          hold(m, {u.x, 0, -.2f}, {u.y, top, .1f}, SF_METAL, false);
        }
        hold(m, {a, top, -.5f}, {b, H, 0}, SF_BRICK, false);
      }
      std::sort(gap.begin(), gap.end(), [](vec2 a, vec2 b) { return a.x < b.x; });
      float x = 0;
      gap.push_back({w, w});
      for (vec2 g : gap) {
        if (g.x > x + .02f) hold(m, {x, 0, -.5f}, {g.x, H, 0}, SF_BRICK, false);
        x = g.y;
      }
    });
    for (auto *q : here) townHall(*q);
    return H;
  }
  // Floor, ceiling, walls of plain paint with a rail of colour, and rows of lights. The rooms go on the frame of hallAt(): x further in, z to the right.
  static mat4 hallAt(const Ward &w) { return mAt({w.door.x, CURB + .03f, w.door.y}, w.yaw()); }
  void hallShell(const Ward &w, unsigned wall, unsigned floor, unsigned rail_, bool dim = false) {  // dim: a dark ceiling with few warm lamps
    const mat4 X = hallAt(w);
    const float N = w.N, L = w.L, R = w.R, C = w.H - .35f, B = -.3f, f = w.front * .5f + .1f;
    const Finish paint = S(wall, M_PLAIN, .8f);
    MB m = mb();
    m.X = X;
    m.st = S(floor, M_PLAIN, .3f);  // smooth: no snow lies on it, as it would on M_STONE
    m.quad({-.4f, 0, R}, {N, 0, R}, {N, 0, -L}, {-.4f, 0, -L});
    m.st = S(rgb(floor) * .72f, M_PLAIN, .45f);
    for (float x = 1.2f; x < N; x += 1.2f) m.quad({x, .012f, R}, {x + .025f, .012f, R}, {x + .025f, .012f, -L}, {x, .012f, -L});
    for (float z = -L + 1.2f; z < R; z += 1.2f) m.quad({-.4f, .012f, z + .025f}, {N, .012f, z + .025f}, {N, .012f, z}, {-.4f, .012f, z});
    m.st = S(dim ? 0x16244a : 0xe4e4de, M_PLAIN, .9f, .05f);
    m.quad({B, C, -L}, {N, C, -L}, {N, C, R}, {B, C, R});
    auto side = [&](vec3 lo, vec3 hi) { lump(X, lo, hi, paint, 0), lumpSolid(X, lo, hi, SF_BRICK); };
    side({N, 0, -L - .4f}, {N + .4f, w.H, R + .4f});
    side({B, 0, -L - .4f}, {N, w.H, -L});
    side({B, 0, R}, {N, w.H, R + .4f});
    lump(X, {.34f, 0, -L}, {.42f, C, -f}, paint, 0);  // inside of the wall one came through
    lump(X, {.34f, 0, f}, {.42f, C, R}, paint, 0);
    lump(X, {.34f, w.top, -f}, {.42f, C, f}, paint, 0);
    if (rail_)
      for (float z : {-L, R - .04f}) lump(X, {.42f, .82f, z}, {N, .98f, z + .04f}, S(rail_, M_PLAIN, .5f), 0);
    for (float x = std::min(2.5f, N * .5f); x < N - 1; x += 4.4f)
      for (float z = -L + std::min(2.4f, (L + R) * .5f), i = 0; z < R - .8f; z += 4.4f, i++) {
        lump(X, {x - .28f, C - .06f, z - .85f}, {x + .28f, C - .02f, z + .85f}, S(dim ? 0xffd8a0 : 0xf4f8ff, M_GLOW, .5f, dim ? .3f : .5f), 0);
        if (((int)i + (int)(x / 4.4f)) % 2 == 0) lights.push_back({xform(X, vec3{x, C - .5f, z}), (dim ? vec3{1, .82f, .6f} * 2.6f : vec3{.95f, .97f, 1} * 3.4f), 9.5f, {0, 0, 0}, 0});
      }
  }
  void townHall(const Ward &w) {
    if (w.er || w.rooms == "lobby") {
      hallShell(w, 0xe6e2d4, 0xc6c8c0, w.er ? 0x9a3a34 : 0x3f6a8a);
      return hospitalRooms(w);
    }
    if (w.rooms == "casino") {
      hallShell(w, 0x1a2244, 0x1c1820, 0, true);
      return casinoRooms(w);
    }
    hallShell(w, 0xe6e2d4, 0xc6c8c0, 0);
  }
  // nothing rougher than .55: snow would lie on it
  void hospitalRooms(const Ward &w) {
    const mat4 X = hallAt(w);
    const float N = w.N, L = w.L, R = w.R, C = w.H - .35f;
    const Finish paint = S(0xe6e2d4, M_PLAIN, .5f), steel = S(0xb4b8ba, M_METAL, .35f, 0, .5f), white = S(0xf0f0ec, M_PLAIN, .5f), wood = S(0xa07848, M_WOOD, .5f), dark = S(0x202428, M_PLAIN, .4f);
    auto box = [&](vec3 lo, vec3 hi, Finish f, int surf = -1) {
      lump(X, lo, hi, f, 0);
      if (surf >= 0) lumpSolid(X, lo, hi, surf);
    };
    auto sign = [&](vec3 p, vec3 n, const char *s, unsigned bg, float h, float wide = 0, float glow = .3f) {  // p: its middle
      MB m = on(X, p, n);
      const float q = wide > 0 ? wide : typeW(tType[0], s, h) + h * 1.2f;
      m.st = S(bg, M_PLAIN, .5f, glow * .25f);
      m.bbox({-q * .5f, -h * .8f, 0}, {q * .5f, h * .8f, .05f}, 0);
      shopName(m, s, 0, 0, 0, .09f, q - h * .4f, h, 0xffffff, glow);
    };
    auto hang = [&](float x, float z, const char *s, unsigned bg, float h = .26f) {
      sign({x, C - .42f, z}, {-1, 0, 0}, s, bg, h);
      sign({x + .03f, C - .42f, z}, {1, 0, 0}, s, bg, h);
    };
    auto stripe = [&](float x0, float z0, float x1, float z1, unsigned c) {  // on the floor
      MB m = mb();
      m.X = X;
      m.st = S(c, M_PLAIN, .45f);
      const float t = .06f;
      const vec3 a{std::min(x0, x1) - t, .035f, std::min(z0, z1) - t}, b{std::max(x0, x1) + t, .035f, std::max(z0, z1) + t};
      m.quad({a.x, a.y, b.z}, b, {b.x, a.y, a.z}, a);
    };
    auto doors = [&](vec3 p, vec3 n, const char *s, unsigned c) {  // closed, on a wall
      MB m = on(X, p, n);
      m.st = steel;
      m.bbox({-1.2f, 0, 0}, {1.2f, 2.35f, .06f}, 0);
      m.st = S(0x8a9aa0, M_PLAIN, .5f);
      for (float e : {-1.f, 1.f}) {
        m.st = S(0xc8b48c, M_WOOD, .5f);
        m.bbox({std::min(e * .04f, e * 1.1f), 0, .06f}, {std::max(e * .04f, e * 1.1f), 2.25f, .10f}, 0);
        m.st = S(0x2a3238, M_PLAIN, .15f);
        m.bbox({e * .3f - .12f, 1.2f, .10f}, {e * .3f + .12f, 1.9f, .13f}, 0);
        m.st = steel;
        m.bbox({std::min(e * .12f, e * .95f), .95f, .10f}, {std::max(e * .12f, e * .95f), 1.05f, .15f}, 0);
      }
      sign(p + vec3{0, 2.68f, 0}, n, s, c, .26f);
    };
    for (float z : {-.95f, .95f}) {  // keeps cars out
      MB m = mb();
      m.X = X;
      m.st = S(0xd8b020, M_PLAIN, .5f);
      m.cyl({-1.3f, -.5f, z}, {-1.3f, .95f, z}, .1f, .1f, 10, true);
      solid(SOL_CYL, xform(X, vec3{-1.3f, 0, z}), {.11f, 0, .11f}, 0, 0, CURB + 1, CURB + 1, SF_METAL, true);
    }
    box({.6f, .005f, -1.4f}, {2.8f, .02f, 1.4f}, S(0x34383c, M_PLAIN, .5f));  // mat
    const unsigned seat = w.er ? 0x3f6a78 : 0x5a5a78;
    for (size_t i = 0; i < w.chair.size(); i++) {
      const vec3 q = w.chair[i];
      const float e = fabsf(q.y) < 1 ? 1.f : -1.f;  // which way it looks
      box({q.x - .23f, .40f, q.z - .28f}, {q.x + .23f, .46f, q.z + .28f}, S(seat, M_PLAIN, .5f));
      box({q.x - e * .25f - .03f, .46f, q.z - .28f}, {q.x - e * .25f + .03f, .92f, q.z + .28f}, S(seat, M_PLAIN, .5f));
      if (i % 3 == 0) box({q.x - .2f, 0, q.z - .02f}, {q.x + .2f, .40f, q.z + .02f}, steel);
      lumpSolid(X, {q.x - .28f, 0, q.z - .3f}, {q.x + .28f, .44f, q.z + .3f}, SF_METAL);
    }
    auto counter = [&](float x0, float x1, float z0, float z1, unsigned c) {
      box({x0, 0, z0}, {x1, 1.04f, z1}, wood, SF_WOOD);
      box({x0 - .06f, 1.04f, z0 - .06f}, {x1 + .06f, 1.1f, z1 + .06f}, S(c, M_PLAIN, .35f));
    };
    auto screen = [&](float x, float z, float e) {  // it is 2002; e: which way it looks along x
      box({x - .18f, 1.1f, z - .2f}, {x + .18f, 1.48f, z + .2f}, S(0xc8c4b4, M_PLAIN, .5f));
      box({x + e * .18f - .005f, 1.15f, z - .16f}, {x + e * .18f + .005f, 1.43f, z + .16f}, S(0x5a8ab0, M_GLOW, .4f, .15f));
    };
    if (w.er) {
      const float P = WARD_P, g = w.gate;
      box({P, 0, -L}, {P + .25f, w.H, g - 1.6f}, paint, SF_BRICK);
      box({P, 0, g + 1.6f}, {P + .25f, w.H, R}, paint, SF_BRICK);
      box({P, 2.5f, g - 1.6f}, {P + .25f, w.H, g + 1.6f}, paint, SF_BRICK);
      for (float z : {g - 1.6f, g + 1.52f}) box({P - .06f, 0, z}, {P + .31f, 2.5f, z + .08f}, steel);
      sign({P - .01f, 2.85f, g}, {-1, 0, 0}, "TREATMENT AREA", 0xb01c20, .3f);
      sign({P + .26f, 2.85f, g}, {1, 0, 0}, "EXIT", 0x207040, .3f);
      counter(11, 11.7f, -6, 3, 0x30505a);
      for (float z : {-4.4f, -.2f}) screen(11.4f, z, 1);
      sign({P - .01f, 2.55f, -1.5f}, {-1, 0, 0}, "REGISTRATION", 0x1c5a9c, .42f);
      hang(4, -L * .5f - 1, "WAITING ROOM", 0x1c5a9c);
      hang(9.6f, 2, "TRIAGE", 0xb01c20);
      box({.44f, 1.5f, -L + 2.2f}, {.52f, 2.3f, -L + 3.6f}, S(0x18202a, M_GLOW, .3f, .03f));
      const unsigned way[] = {0xc82028, 0xe07818, 0x2060b0, 0x2a8a48, 0xe0c020};
      for (int i = 0; i < 5; i++) {  // the colours of the zones, from the door through the gate and off to both sides
        const float o = i * .2f, z0 = -.4f + o, z1 = g - .4f + o;
        stripe(1, z0, 8.6f - o, z0, way[i]);
        stripe(8.6f - o, z0, 8.6f - o, z1, way[i]);
        stripe(8.6f - o, z1, i ? P + 2.4f + o : N - 5, z1, way[i]);
        if (i == 4)
          stripe(P + 2.4f + o, z1, P + 2.4f + o, R - .3f, way[i]);
        else if (i)
          stripe(P + 2.4f + o, -L + .3f, P + 2.4f + o, z1, way[i]);
      }
      doors({P + 3, 0, -L + .005f}, {0, 0, 1}, "ZONES A B C", 0xc86414);
      doors({P + 3.2f, 0, R - .005f}, {0, 0, -1}, "ZONE E", 0xa88c10);
      counter(18.6f, 19.3f, -6, 1.5f, 0x30505a);  // the nurses' island
      counter(22, 22.7f, -6, 1.5f, 0x30505a);
      for (float z : {-5.f, -3.f, .4f}) screen(19, z, 1), screen(22.3f, z, -1);
      hang(18.6f, -2.2f, "NURSES", 0x2a6a4a);
      for (size_t i = 0; i < w.bay.size(); i++) {
        const float z = w.bay[i], hw = (L + R) / w.bay.size() * .5f;
        if (i) {
          box({N - 3.4f, .35f, z - hw - .02f}, {N - .3f, 2.2f, z - hw + .02f}, S(i & 1 ? 0x8ab0a8 : 0x9ab4c8, M_PLAIN, .5f));
          lumpSolid(X, {N - 3.4f, 0, z - hw - .05f}, {N, 2.2f, z - hw + .05f}, SF_METAL);
        }
        box({N - 3.42f, 2.2f, z - hw}, {N - 3.38f, 2.24f, z + hw}, steel);
        box({N - 2.5f, .5f, z - .45f}, {N - .35f, .58f, z + .45f}, steel);  // bed, its head at the wall
        box({N - 2.45f, .58f, z - .42f}, {N - .4f, .74f, z + .42f}, white);
        box({N - .85f, .74f, z - .3f}, {N - .45f, .84f, z + .3f}, white);
        for (float x : {N - 2.4f, N - .5f}) box({x - .03f, 0, z - .4f}, {x + .03f, .5f, z + .4f}, steel);
        for (float s : {-.47f, .47f}) box({N - 1.9f, .8f, z + s - .015f}, {N - .9f, .98f, z + s + .015f}, steel);
        lumpSolid(X, {N - 2.5f, 0, z - .48f}, {N - .35f, .8f, z + .48f}, SF_METAL);
        if (i % 3 == 1) {  // somebody asleep in it
          MB m = mb();
          m.X = X;
          m.st = S(0x7aa0b8, M_PLAIN, .5f);
          m.ball({N - 1.65f, .76f, z}, {.8f, .16f, .3f}, 14, 8);
          m.st = S(i & 2 ? 0xc89878 : 0x8a5a40, M_PLAIN, .5f);
          m.ball({N - .68f, .93f, z}, {.12f, .1f, .09f}, 10, 8);
        } else
          box({N - 2.46f, .70f, z - .46f}, {N - 1.3f, .77f, z + .46f}, S(0x7aa0b8, M_PLAIN, .5f));
        box({N - .25f, 1.5f, z + .7f}, {N, 1.95f, z + 1.2f}, dark);
        box({N - .27f, 1.56f, z + .76f}, {N - .25f, 1.89f, z + 1.14f}, S(0x40d070, M_GLOW, .4f, .2f));
        MB p = mb();
        p.X = X;
        p.st = steel;
        p.cyl({N - .8f, 0, z + .85f}, {N - .8f, 1.95f, z + .85f}, .02f, .02f, 6, true);
        p.st = S(0xd8e4e8, M_PLAIN, .2f);
        p.ball({N - .8f, 1.75f, z + .93f}, {.05f, .13f, .08f}, 8, 6);
        const std::string no = "BED " + std::to_string(i + 1);
        for (float e : {-1.f, 1.f}) sign({N - 3.4f + e * .02f, 2.42f, z}, {e, 0, 0}, no.c_str(), 0x406a7a, .18f);
      }
    } else {
      const float c = (R - L) * .5f;
      counter(8.4f, 9.2f, c - 2.6f, c + 2.6f, 0x2c4a6a);
      screen(8.9f, c - .6f, 1);
      sign({8.39f, .6f, c}, {-1, 0, 0}, "INFORMATION", 0x1c5a9c, .34f);
      hang(3.2f, c, w.title.c_str(), 0x24506a, .3f);
      const float b = std::min(L, R) > 4 ? -L : R;
      auto shop = [&](float x0, float x1, const char *s, unsigned bg, unsigned glow) {  // a lit front in the left wall
        if (x1 > N - 3) return;
        const float x = (x0 + x1) * .5f, h = (x1 - x0) * .5f;
        MB m = on(X, {x, 0, -L + .005f}, {0, 0, 1});
        m.st = S(glow, M_GLOW, .5f, .12f);
        m.bbox({-h, .5f, 0}, {h, 2.2f, .03f}, 0);
        m.st = steel;
        for (int i = 0; i <= 4; i++) m.bbox({-h + h * i * .5f - .04f, 0, .03f}, {-h + h * i * .5f + .04f, 2.3f, .1f}, 0);
        m.bbox({-h, .42f, .03f}, {h, .54f, .1f}, 0);
        for (int y = 0; y < 3; y++)
          for (int i = 0; i < 12; i++) {
            m.st = S(vec3{.3f + .5f * e_(y * 7 + 3, i), .3f + .5f * e_(y + 11, i * 3), .3f + .5f * e_(y + 5, i * 5)}, M_PLAIN, .5f);
            m.bbox({-h + .25f + i * (2 * h - .5f) / 12, .62f + y * .5f, .03f}, {-h + .25f + (i + .7f) * (2 * h - .5f) / 12, .8f + y * .5f + .12f * e_(y, i), .07f}, 0);
          }
        sign({x, 2.6f, -L + .01f}, {0, 0, 1}, s, bg, .3f, 2 * h);
      };
      (void)b;
      shop(4, 10, "GIFT SHOP", 0x7a3a5a, 0xf0d8b0);
      shop(12, 18, "PHARMACY", 0x2a7a4a, 0xe0f0e0);
      if (N > 26) {
        counter(14, 19, R - 1.9f, R - 1.3f, 0x4a2c1c);
        sign({16.5f, 2.55f, R - .02f}, {0, 0, -1}, "COFFEE", 0x5a2e1a, .42f, 4.4f);
        box({14.4f, 1.0f, R - .5f}, {15.6f, 1.5f, R - .05f}, steel);
        for (float x : {15.f, 18.f})
          for (float z : {R - 4.2f, R - 6.8f}) {
            MB m = mb();
            m.X = X;
            m.st = wood;
            m.cyl({x, .7f, z}, {x, .75f, z}, .45f, .45f, 16, true);
            m.st = steel;
            m.cyl({x, 0, z}, {x, .7f, z}, .04f, .04f, 6, false);
            solid(SOL_CYL, xform(X, vec3{x, 0, z}), {.45f, 0, .45f}, 0, 0, CURB + .75f, CURB + .75f, SF_WOOD, true);
            for (float e : {-.8f, .8f}) box({x + e - .2f, .40f, z - .2f}, {x + e + .2f, .46f, z + .2f}, dark), box({x + e - .02f, 0, z - .02f}, {x + e + .02f, .4f, z + .02f}, steel);
          }
        counter(22, 29, R - 1.6f, R - 1, 0x2c4a6a);
        sign({25.5f, 2.55f, R - .02f}, {0, 0, -1}, "PATIENT REGISTRATION", 0x1c5a9c, .3f);
      }
      const int n = std::max(2, std::min(4, (int)((L + R - 3) / 2.6f)));
      for (int i = 0; i < n; i++) {  // lifts
        const float z = c + (i - (n - 1) * .5f) * 2.5f;
        MB m = on(X, {N - .005f, 0, z}, {-1, 0, 0});
        m.st = dark;
        m.bbox({-.95f, 0, 0}, {.95f, 2.4f, .06f}, 0);
        m.st = S(0xc0c4c6, M_METAL, .25f, 0, .8f);
        for (float e : {-1.f, 1.f}) m.bbox({std::min(e * .02f, e * .8f), 0, .06f}, {std::max(e * .02f, e * .8f), 2.25f, .1f}, 0);
        m.st = S(0xf0a030, M_GLOW, .4f, .3f);
        m.bbox({-.16f, 2.46f, 0}, {.16f, 2.6f, .04f}, 0);
      }
      sign({N - .01f, 2.88f, c}, {-1, 0, 0}, "ELEVATORS", 0x24506a, .3f);
      const unsigned way[] = {0xc82028, 0x2060b0, 0xe07818, 0x2a8a48};
      for (int i = 0; i < 4; i++) {
        const float z0 = -.3f + i * .2f, x1 = N - 2.2f - i * .2f;
        stripe(1, z0, x1, z0, way[i]);
        stripe(x1, -L + .3f, x1, z0, way[i]);
      }
      doors({N - 2.5f, 0, -L + .005f}, {0, 0, 1}, "ZONES A B C D", 0x24506a);
    }
  }
  // Free-standing things. m: where, face: compass bearing, of: a point inside the building whose floor it goes by.
  // helipad: r. board: w h (of a letter) y (its foot) bg ink post rows (first sign of a row: ! white on red, + white on blue). entrance: w d y t wall doors (width) glass. ambulance: one to drive, see Traffic::townSpots.
  void townHelipad(const mat4 &X, const TownLook &k, bool fine) {
    const float r = k.num("r", 10), a = r * .62f, b = r * .2f;
    MB m = mb();
    m.X = X;
    const vec3 o = xform(X, vec3{0, 0, 0});  // lies on the ground, whatever its slope: machines stand on it at that height
    auto at = [&](float x, float z, float y) {
      const vec3 q = xform(X, {x, 0, z});
      return vec3{x, y + gTown.lift(q.x, q.z) - gTown.lift(o.x, o.z), z};
    };
    auto flat = [&](float x0, float z0, float x1, float z1, float y, unsigned c) {
      m.st = S(c, M_PLAIN, .5f);  // kept clear of snow
      const int n = std::max(1, (int)((x1 - x0) / 3)), l = std::max(1, (int)((z1 - z0) / 3));
      for (int i = 0; i < n; i++)
        for (int j = 0; j < l; j++) {
          const float a0 = lerp(x0, x1, (float)i / n), a1 = lerp(x0, x1, (i + 1.f) / n), b0 = lerp(z0, z1, (float)j / l), b1 = lerp(z0, z1, (j + 1.f) / l);
          m.quad(at(a0, b1, y), at(a1, b1, y), at(a1, b0, y), at(a0, b0, y));
        }
    };
    m.st = S(k.ink("wall", 0xb4b2aa), M_PLAIN, .5f);
    for (int j = 0; j < 4; j++)
      for (int i = 0; i < 32; i++) {
        const float a0 = TAU * i / 32, a1 = TAU * (i + 1) / 32, r0 = r * j / 4, r1 = r * (j + 1) / 4;
        m.quad(at(r0 * cosf(a1), r0 * sinf(a1), .04f), at(r1 * cosf(a1), r1 * sinf(a1), .04f), at(r1 * cosf(a0), r1 * sinf(a0), .04f), at(r0 * cosf(a0), r0 * sinf(a0), .04f));
      }
    flat(-a, -b, a, b, .08f, 0xeeeeea);
    flat(-b, -a, b, -b, .08f, 0xeeeeea), flat(-b, b, b, a, .08f, 0xeeeeea);
    const float h = r * .16f, w = r * .11f, t = r * .045f;  // the H, red on the cross
    flat(-h, -w - t, h, -w, .12f, 0xc02020), flat(-h, w, h, w + t, .12f, 0xc02020), flat(-t * .5f, -w, t * .5f, w, .12f, 0xc02020);
    if (!fine) return;
    for (int i = 0; i < 16; i++) {
      const float c = TAU * i / 16;
      const vec3 p = at(cosf(c) * (r - .35f), sinf(c) * (r - .35f), .02f);
      m.st = S(0x50e070, M_GLOW, .4f, .7f);
      m.cyl(p, p + vec3{0, .14f, 0}, .09f, .07f, 6, true);
      if (i % 4 == 0) lights.push_back({xform(X, p + vec3{0, .7f, 0}), vec3{.3f, 1, .45f} * 1.6f, 8, {0, 0, 0}, 0});
    }
    const vec3 p{-r - 5, 0, r * .5f};  // wind sock
    m.st = S(0xd8d8d4, M_METAL, .5f, 0, .3f);
    m.cyl(p, p + vec3{0, 6, 0}, .07f, .05f, 6, true);
    for (int i = 0; i < 5; i++) {
      m.st = S(i & 1 ? 0xf0f0ea : 0xe06020, M_CLOTH, .9f);
      m.cyl(p + vec3{.1f + i * .45f, 5.8f - i * .06f, 0}, p + vec3{.55f + i * .45f, 5.74f - i * .06f, 0}, .3f - i * .035f, .265f - i * .035f, 8, false);
    }
    solid(SOL_CYL, xform(X, p), {.09f, 0, .09f}, 0, 0, 6, 6, SF_METAL, true);
  }
  // A beer garden in its own right or up on a flat roof. Centre m, face out
  // to the street, w along it and d back, y of the deck, shade of the parasols.
  void townPatio(const mat4 &X, const TownLook &k, bool fine) {
    const float a = k.num("d", 8) * .5f, b = k.num("w", 12) * .5f, y = k.num("y", 0);
    if (a < 1.8f || b < 2) return;
    const bool roof = y > 1;
    MB m = mb();
    m.X = X;
    const Finish iron = S(0x232325, M_METAL, .52f), wood = S(0xb07b49, M_WOOD, .7f);
    const auto block = [&](vec3 lo, vec3 hi, Finish f, int surf) {
      m.st = f;
      m.bbox(lo, hi, 4);
      if (fine) lumpSolid(X, lo, hi, surf);
    };
    block({-a, y - .33f, -b}, {a, y, b}, S(0x817873, M_STONE, .88f), SF_BRICK);
    const float gate = roof ? 0 : 1.35f;
    for (float s : {-1.f, 1.f}) {
      const float z = s * b, mid = s * (b + gate) * .5f, span = (b - gate) * .5f;
      const float h = roof ? .2f : .78f;
      block({a - .26f, y, mid - span}, {a, y + h, mid + span}, townMat(k, k.ink("wall", 0xc4a578), "brick"), SF_BRICK);
      m.st = iron;
      for (float t : {h, 1.08f}) {
        m.box({a - .13f, y + t, mid}, {.045f, .035f, span});
        m.box({0, y + t, z}, {a, .035f, .045f});
      }
      if (!fine) continue;
      lumpSolid(X, {a - .22f, y + h, mid - span}, {a, y + 1.1f, mid + span}, SF_METAL);
      lumpSolid(X, {-a, y, z - .05f}, {a, y + 1.1f, z + .05f}, SF_METAL);
      for (int i = 0, n = (int)ceilf(a / .65f); i <= n; i++)
        m.box({lerp(-a, a, (float)i / n), y + .55f, z}, {.04f, .55f, .04f});
      for (int i = 0, n = (int)ceilf(span / .47f); i <= n; i++) {
        const float x = lerp(mid - span, mid + span, (float)i / n);
        m.box({a - .13f, y + .55f, x}, {.03f, .55f, .03f});
      }
      if (!roof)
        for (float x : {s * gate, mid, z})
          block({a - .38f, y, x - .2f}, {a + .05f, y + 1.48f, x + .2f}, townMat(k, k.ink("wall", 0xc4a578), "brick"), SF_BRICK);
    }
    if (!fine) return;
    // Leave an aisle from the gate, along one side if only one row fits.
    const int rows = std::max(1, (int)(a / 1.9f)), pairs = (int)((b - 1) / 2.8f);
    for (int i = 0; i < rows; i++)
      for (int j = -pairs; j < std::max(1, pairs); j++) {
        const float x = lerp(-a, a, (i + .5f) / rows), z = pairs ? (j + .5f) * (b - 1) / pairs + (j < 0 ? -1 : 1) : 1.32f - b;
        lumpSolid(X, {x - .94f, y, z - .79f}, {x + .94f, y + .75f, z + .79f}, SF_WOOD);
        m.st = wood;
        m.box({x, y + .73f, z}, {.95f, .04f, .37f});
        for (float s : {-1.f, 1.f}) {
          m.box({x, y + .42f, z + s * .68f}, {.95f, .035f, .14f});
          m.box({x + s * .69f, y + .35f, z}, {.06f, .35f, .3f});
          m.box({x + s * .69f, y + .35f, z}, {.06f, .05f, .78f});
        }
        if ((i + j) % 2 || !k.has("shade")) continue;
        m.st = iron;
        m.box({x, y + 1.23f, z}, {.035f, 1.23f, .035f});
        m.st = S(k.ink("shade", 0x32483c), M_CLOTH, .9f);
        m.cyl({x, y + 2.14f, z}, {x, y + 2.59f, z}, 1.28f, .08f, 8, true);
      }
  }
  // An open park gate. Leave the path clear between the taller piers.
  void townParkGate(const mat4 &X, const TownLook &k, bool fine) {
    const float w = k.num("w", 8) * .5f, d = k.num("wing", 4), h = k.num("h", 3.6f);
    const Finish stone = townMat(k, k.ink("wall", 0xbcb19a)), cap = S(0x9e9686, M_STONE, .89f, 0, .5f);
    for (float s : {-1.f, 1.f}) {
      const float z = s * (w + d * .5f);
      lump(X, {-.4f, -.32f, z - d * .5f}, {.4f, .65f, z + d * .5f}, stone);
      lump(X, {-.46f, .65f, z - d * .5f}, {.46f, .78f, z + d * .5f}, cap);
      if (fine) lumpSolid(X, {-.41f, 0, z - d * .5f}, {.41f, .78f, z + d * .5f});
      for (int i : {0, 1}) {
        const float a = s * (w + d * i), y = i ? h * .73f : h, r = i ? .46f : .61f;
        lump(X, {-r, -.3f, a - r}, {r, y, a + r}, stone);
        lump(X, {-r - .09f, y, a - r - .09f}, {r + .09f, y + .17f, a + r + .09f}, cap);
        if (fine) {
          lump(X, {-r - .08f, -.24f, a - r - .08f}, {r + .08f, .38f, a + r + .08f}, cap);
          lumpSolid(X, {-r, 0, a - r}, {r, y + .17f, a + r});
        }
      }
    }
  }
  // Low stone edging with an iron chain between posts. Break the run at each path.
  void townChain(const mat4 &X, const TownLook &k, bool fine) {
    const float w = k.num("w", 6);
    const int n = std::max(1, (int)roundf(w / 3.1f));
    const float step = w / n;
    MB m = mb();
    m.X = X;
    auto ground = [&](float z) {
      const vec3 p = xform(X, {0, 0, z});
      return gTown.lift(p.x, p.z);
    };
    const Finish iron = S(0x222522, M_PLAIN, .6f);
    float y = ground(-w * .5f);
    for (int i = 0; i <= n; i++) {
      const float z = step * i - w * .5f, h = ground(z);
      m.st = iron;
      m.bbox({-.052f, h, z - .052f}, {.052f, h + .96f, z + .052f}, 4);
      if (fine) m.bbox({-.084f, h + .86f, z - .084f}, {.084f, h + .93f, z + .084f}, 0);
      if (!i) continue;
      const auto at = [&](float t) { return vec3{0, lerp(y, h, t), z - step + t * step}; };
      if (fine) {
        const auto link = [&](float t) { return at(t) + vec3{0, .81f - 1.24f * t * (1 - t), 0}; };
        for (int j = 0; j < 4; j++) strut(m, link(j * .25f), link((j + 1) * .25f), .037f, .037f);
        lumpSolid(X, {-.08f, std::min(h, y) - .2f, z - step}, {.08f, (y + h) * .5f + .61f, z}, SF_METAL);
      }
      m.st = S(0x958772, M_STONE, .87f, 0, 1);
      strut(m, at(0), at(1), .29f, .31f, true);
      y = h;
    }
  }
  void townBoard(const mat4 &X, const TownLook &k, bool fine) {
    std::vector<std::string> row;
    for (const char *p = plazaRows(X, k); *p;) {
      const size_t n = strcspn(p, ",");
      row.push_back({p, p + n});
      p += n + (p[n] == ',');
    }
    const float h = k.num("h", .5f), w = k.num("w", 4), y = k.num("y", 0), d = k.num("d", .3f), q = h * 1.55f, foot = k.num("foot", 0), H = foot + row.size() * q + h * .3f;
    const bool panel = k.has("bg");
    if (panel) lump(X, {-d * .5f, y, -w * .5f}, {d * .5f, y + H, w * .5f}, S(k.ink("bg", 0), M_PLAIN, .6f), y > 0 ? 0 : 4);
    if (panel && k.has("post") && y > 0) {
      const float r = k.num("post", .15f) * .5f;
      for (float z : {-.35f * w, .35f * w}) {
        lump(X, {-r, -.2f, z - r}, {r, y, z + r}, S(0x383739, M_METAL, .5f), 4);
        if (fine) lumpSolid(X, {-r, 0, z - r}, {r, y, z + r}, SF_METAL);
      }
    }
    if (fine && y < 1 && panel) lumpSolid(X, {-d * .5f, 0, -w * .5f}, {d * .5f, y + H, w * .5f}, SF_METAL);
    for (float s : {1.f, -1.f}) {
      if (s < 0 && !k.num("both", 0)) break;
      MB m = on(X, {panel ? s * d * .5f : 0, y, 0}, {s, 0, 0});
      for (size_t i = 0; i < row.size(); i++) {
        const char c = row[i][0];
        const bool red = c == '!', box = red || c == '+';
        const float at = H - h * .15f - (i + .5f) * q;
        if (box && row[i].size() == 1) {  // a mural: a band without words is painted, not lit
          muralBand(m, w - .12f, at, q * .92f, red ? k.ink("red", 0xc81c22) : k.ink("blue", 0x1c5a9c), k.ink("bg", 0x1c1c20), (uint32_t)(w * 97 + i * 13), fine);
          continue;
        }
        if (box) {
          m.st = S(red ? k.ink("red", 0xc81c22) : k.ink("blue", 0x1c5a9c), M_PLAIN, .5f, .1f);
          m.bbox({-w * .5f + .06f, at - q * .46f, 0}, {w * .5f - .06f, at + q * .46f, .05f}, 16);
        }
        shopName(m, row[i].c_str() + box, 0, 0, at, box ? .1f : .05f, w - h * .5f, h, box ? 0xffffff : k.ink("ink", 0xf4f4f0), k.num("glow", box ? .35f : .15f));
      }
    }
  }
  // ---- a wall made up piece by piece: x out of it, "m" its foot, "of" a place in the building whose floor counts ----
  // panes: n windows w x h, step apart, sill y, rows of them "next" apart; trim: raised surround so wide "tw", frame, bar (height of the crossbar, share), curtain (rows that have one)
  void townPanes(const mat4 &X, const TownLook &k, bool fine) {
    const int n = (int)k.num("n", 1), rows = (int)k.num("rows", 1);
    const float w = k.num("w", 1), h = k.num("h", 1), step = k.num("step", 2), y = k.num("y", 1), up = k.num("next", 3), t = k.num("tw", .1f), bar = k.num("bar", 0);
    const Finish trim = S(k.ink("trim", 0xe0d8c0), M_PLAIN, .85f), frame = S(k.ink("frame", 0xd8d4c8), M_PLAIN, .6f), glass = S(0x262c30, M_PLAIN, .12f), cloth = S(0xa8a49a, M_PLAIN, .8f);
    MB m = on(X, {0, 0, 0}, {1, 0, 0});
    for (int r = 0; r < rows; r++)
      for (int i = 0; i < n; i++) {
        const float c = (i - (n - 1) * .5f) * step, y0 = y + r * up;
        m.st = trim;
        m.bbox({c - w * .5f - t, y0 - t, -.05f}, {c + w * .5f + t, y0 + h + t, .05f}, 0);
        m.st = glass;
        m.quad({c - w * .5f, y0, .06f}, {c + w * .5f, y0, .06f}, {c + w * .5f, y0 + h, .06f}, {c - w * .5f, y0 + h, .06f});
        if (!fine) continue;
        if (r < k.num("curtain", 0)) {
          m.st = cloth;
          for (float s : {-1.f, 1.f}) m.quad({c + s * w * .34f - w * .14f, y0, .064f}, {c + s * w * .34f + w * .14f, y0, .064f}, {c + s * w * .34f + w * .14f, y0 + h, .064f}, {c + s * w * .34f - w * .14f, y0 + h, .064f});
        }
        m.st = frame;
        for (float s : {-1.f, 1.f}) m.bbox({c + s * (w * .5f - .03f) - .03f, y0, .05f}, {c + s * (w * .5f - .03f) + .03f, y0 + h, .09f}, 16);
        for (float q : {0.f, h - .06f, bar * h})
          if (q > 0 || !bar || q == 0) m.bbox({c - w * .5f, y0 + q, .05f}, {c + w * .5f, y0 + q + .06f, .09f}, 16);
      }
  }
  // band: a flat strip of another colour, w x h at y; arch: of an arch so high over its feet, h then its breadth
  void townBand(const mat4 &X, const TownLook &k, bool fine) {
    const float w = k.num("w", 1), h = k.num("h", 1), y = k.num("y", 0), d = k.num("d", .06f), a = k.num("arch", 0);
    MB m = on(X, {0, 0, 0}, {1, 0, 0});
    m.st = S(k.ink("col", 0xd8ccaa), M_PLAIN, .85f);
    if (a <= 0) return m.bbox({-w * .5f, y, -.05f}, {w * .5f, y + h, d}, 0);
    const int n = fine ? 14 : 6;
    for (int i = 0; i < n; i++) {
      const float u = -1 + 2.f * i / n, v = -1 + 2.f * (i + 1) / n, p = y + a * (1 - u * u), q = y + a * (1 - v * v), x0 = u * w * .5f, x1 = v * w * .5f;
      m.quad({x0, p, d}, {x1, q, d}, {x1, q + h, d}, {x0, p + h, d});
      m.quad({x0, p + h, d}, {x1, q + h, d}, {x1, q + h, 0}, {x0, p + h, 0});
      m.quad({x0, p, 0}, {x1, q, 0}, {x1, q, d}, {x0, p, d});
    }
  }
  // porch: a steep roof of beams on heavy posts, w wide, d deep, eave h, rise; behind it a glazed double door between coloured panels. No roof (rise 0): the door alone, in a dark recess
  void townPorch(const mat4 &X, const TownLook &k, bool fine) {
    const float w = k.num("w", 4), d = k.num("d", 3), h = k.num("h", 2.7f), rise = k.num("rise", 0), dw = k.num("doors", 1.9f), dh = 2.2f;
    const Finish beam = S(k.ink("col", 0x3c2c22), M_WOOD, .85f), roof = S(k.ink("roofcol", 0x3a3634), M_ROOF, .9f);
    MB m = on(X, {0, 0, 0}, {1, 0, 0});
    m.st = S(k.ink("panel", 0x2c2826), M_PLAIN, .85f);
    m.bbox({-w * .5f + .2f, 0, -.05f}, {w * .5f - .2f, h, .05f}, 0);
    m.st = S(0x20262a, M_PLAIN, .12f);
    m.quad({-dw * .5f, .05f, .07f}, {dw * .5f, .05f, .07f}, {dw * .5f, dh, .07f}, {-dw * .5f, dh, .07f});
    m.st = S(k.ink("frame", 0xd8d4c8), M_PLAIN, .6f);
    for (float x : {-dw * .5f, -.05f, dw * .5f - .1f}) m.bbox({x, 0, .05f}, {x + .1f, dh, .12f}, 0);
    for (float y : {.02f, .95f, dh - .1f}) m.bbox({-dw * .5f, y, .05f}, {dw * .5f, y + .1f, .11f}, 0);
    if (rise <= 0) return;
    MB b = mb();
    b.X = X;
    const float z = w * .5f - .2f;
    const auto stick = [&](vec3 p, vec3 q, float r) {
      b.st = beam;
      b.cyl(p, q, r, r, 4, true);
    };
    for (float s : {-1.f, 1.f}) {
      for (float x : {d - .25f, .25f}) {
        lump(X, {x - .13f, -.3f, s * z - .13f}, {x + .13f, h, s * z + .13f}, beam, 0);
        if (fine) lumpSolid(X, {x - .13f, 0, s * z - .13f}, {x + .13f, h, s * z + .13f}, SF_WOOD);
      }
      lump(X, {0, h - .26f, s * z - .11f}, {d, h, s * z + .11f}, beam, 0);
      for (float x : {d - .1f, d - 1.6f})
        if (x > .3f) stick({x, h, s * (z + .3f)}, {x, h + rise, 0}, .13f), stick({x, h, s * z * .5f}, {x, h + rise * .5f, 0}, .08f);
    }
    lump(X, {d - .24f, h - .26f, -z}, {d, h, z}, beam, 0);                     // tie beam
    lump(X, {d - .22f, h, -.11f}, {d - .02f, h + rise - .1f, .11f}, beam, 0);  // king post
    b.st = roof;
    for (float s : {-1.f, 1.f}) {
      const vec3 p{0, h - .1f, s * (z + .42f)}, q{d + .3f, h - .1f, s * (z + .42f)}, u{d + .3f, h + rise + .12f, 0}, v{0, h + rise + .12f, 0}, t{0, .14f, 0};
      for (vec3 o : {vec3{}, t}) b.quad(p + o, q + o, u + o, v + o), b.quad(v + o, u + o, q + o, p + o);
      b.quad(p, q, q + t, p + t), b.quad(p + t, q + t, q, p), b.quad(q, u, u + t, q + t), b.quad(q + t, u + t, u, q);
    }
  }
  void townEntrance(const mat4 &X, const TownLook &k, bool fine) {
    const float w = k.num("w", 12), d = k.num("d", 7), y = k.num("y", 3.6f), t = k.num("t", .7f), dw = k.num("doors", std::min(w * .6f, 9.f));
    const Finish F = townMat(k, k.ink("wall", 0xe4e2da), "plain");
    lump(X, {-.2f, y, -w * .5f}, {d, y + t, w * .5f}, F, 0);
    const bool in = k.has("open");  // leads into a hall, which has doors of its own; from afar it needs these
    if (!in || !fine) {
      MB m = on(X, {.22f, 0, 0}, {1, 0, 0});  // a front of glass with sliding doors
      glassWall(m, -dw * .5f, dw * .5f, .25f, y - .25f, 0, (int)k.num("glass", 3), 0, y, 7);
      m.st = S(0xc8ccce, M_METAL, .4f, 0, .4f);
      m.bbox({-dw * .5f - .2f, 0, -.3f}, {dw * .5f + .2f, .25f, .08f}, 0);
      m.bbox({-dw * .5f - .2f, y - .3f, -.3f}, {dw * .5f + .2f, y, .08f}, 0);
      const int n = std::max(2, (int)roundf(dw / 1.5f));
      for (int i = 0; i <= n; i++) m.bbox({-dw * .5f + dw * i / n - .06f, .2f, -.3f}, {-dw * .5f + dw * i / n + .06f, y - .2f, .1f}, 0);
    }
    const int n = (int)k.num("posts", std::max(2.f, roundf(w / 7) + 1));
    for (int i = 0; i < n; i++) {
      const float z = lerp(-w * .5f + .6f, w * .5f - .6f, n > 1 ? (float)i / (n - 1) : .5f);
      MB m = mb();
      m.X = X;
      m.st = F;
      m.cyl({d - .7f, -.5f, z}, {d - .7f, y, z}, .2f, .2f, fine ? 12 : 6, false);
      if (fine) solid(SOL_CYL, xform(X, {d - .7f, 0, z}), {.22f, 0, .22f}, 0, 0, y, y, SF_CONCRETE, true);
    }
    if (!fine) return;
    if (in) lump(X, {-.3f, -.6f, -dw * .5f - .6f}, {std::min(d, 4.2f), .025f, dw * .5f + .6f}, S(0xb8b4aa, M_SIDEWALK, .85f), 4);  // one does not step out onto the lawn
    lumpSolid(X, {0, y, -w * .5f}, {d, y + t, w * .5f}, SF_CONCRETE);
    if (!in) lumpSolid(X, {-.1f, 0, -dw * .5f - .2f}, {.3f, y, dw * .5f + .2f}, SF_CONCRETE);
    for (int i = 0, c = std::max(1, (int)(w / 5)); i < c; i++) {
      const float z = (i + .5f) * w / c - w * .5f;
      lump(X, {d * .35f, y - .05f, z - .9f}, {d * .35f + .25f, y - .01f, z + .9f}, S(0xfff6e4, M_GLOW, .5f, .5f), 0);
      if (i % 2 == 0) lights.push_back({xform(X, {d * .45f, y - .6f, z}), vec3{1, .93f, .8f} * 3.f, 11, {0, 0, 0}, 0});
    }
  }
  // ---- tennis: the coloured ground of a row of courts, and each court with its lines, posts and net ----
  void townPad(const TownLook &k, bool fine) {
    const auto p = k.nums("pad");
    if (p.size() < 8) return;
    MB m = mb();
    m.st = S(k.ink("col", 0x5c8a5c), M_PLAIN, .92f);
    auto P = [&](int i) { return vec3{p[i * 2], CURB + .02f, p[i * 2 + 1]}; };
    const bool up = cross(P(1) - P(0), P(2) - P(0)).y > 0;
    up ? m.quad(P(0), P(1), P(2), P(3)) : m.quad(P(3), P(2), P(1), P(0));
    if (!fine || !k.num("lights", 0)) return;
    const vec3 c = (P(0) + P(1) + P(2) + P(3)) * .25f;
    for (int i = 0; i < 4; i++) {
      const vec3 q = P(i) + norm(c - P(i)) * 1.2f, d = c - q;
      prop(PR_LAMPG, {q.x, CURB, q.z}, atan2f(d.z, d.x));
    }
  }
  void townCourt(const mat4 &X, const TownLook &k, bool fine) {  // x along the court
    const bool pickle = k.is("sport", "pickleball");
    const float L = pickle ? 6.705f : 11.885f, W = pickle ? 3.05f : 5.485f, t = .05f, y = .034f;
    lump(X, {-L - .05f, 0, -W - .05f}, {L + .05f, .028f, W + .05f}, S(k.ink("col", 0x41709c), M_PLAIN, .9f), 4);
    if (!fine) return;
    const Finish C = S(0xf0f0ec, M_PLAIN, .8f);
    auto line = [&](float x0, float z0, float x1, float z1) { lump(X, {x0, 0, z0}, {x1, y, z1}, C); };
    for (float s : {-1.f, 1.f}) {
      line(std::min(s * L, s * (L - .1f)), -W, std::max(s * L, s * (L - .1f)), W);  // base line
      line(-L, std::min(s * W, s * (W - t)), L, std::max(s * W, s * (W - t)));
      const float serve = pickle ? 2.13f : 6.4f, in = pickle ? W : 4.115f;
      line(s * serve - t * .5f, -in, s * serve + t * .5f, in);
      if (!pickle) line(-L, s * in - t * .5f, L, s * in + t * .5f), line(s * L - (s > 0 ? .3f : 0), -t * .5f, s * L + (s > 0 ? 0 : .3f), t * .5f);
      if (pickle) line(std::min(s * serve, s * L), -t * .5f, std::max(s * serve, s * L), t * .5f);
    }
    if (!pickle) line(-6.4f, -t * .5f, 6.4f, t * .5f);
    const float R = W + (pickle ? .3f : .91f), yaw = atan2f(X.m[2], X.m[0]) + PI * .5f;
    const int n = pickle ? 3 : 5;
    MB m = mb();
    m.X = X;
    m.st = S(0x24382e, M_METAL, .5f);
    for (float s : {-1.f, 1.f}) m.cyl({0, 0, s * R}, {0, 1.07f, s * R}, .045f, .045f, 8);
    for (int i = 0; i < n; i++) prop(PR_NET, xform(X, {0, 0, (i + .5f - n * .5f) * 2 * R / n}), yaw);
  }
  // An iron bridge with its walk: goes up and down with the road it carries, and at its ends down to the pavement.
  struct Bow {
    const TownThing &q;
    const TownRoad *road = nullptr;
    vec2 u;
    float L, E, z0, z1;  // half its length, half that of the walk, the walk from z0 to z1 on the right
    Bow(const TownThing &q_, const TownLook &k) : q(q_), u{cosf(q_.yaw), sinf(q_.yaw)} {
      L = q.len * .5f + k.num("over", 1), E = L + 2.5f, z0 = q.hw + .7f, z1 = z0 + 1.9f;
      float best = 9;
      for (auto &r : gTown.road)
        if (r.bridge())
          for (size_t i = 1; i < r.p.size(); i++)
            if (const float d = len(flat(on(r, i, q.p) - vec3{q.p.x, 0, q.p.y})); d < best) best = d, road = &r;
    }
    static vec3 on(const TownRoad &r, size_t i, vec2 p) {
      const vec3 a = r.p[i - 1], e = flat(r.p[i] - a), d = flat(vec3{p.x, 0, p.y} - a);
      return lerp(a, r.p[i], clampf(dot(d, e) / std::max(.01f, dot(e, e)), 0, 1));
    }
    vec2 at(float x, float z) const { return {q.p.x + u.x * x - u.y * z, q.p.y + u.y * x + u.x * z}; }
    vec2 local(vec3 p) const {
      const vec2 d{p.x - q.p.x, p.z - q.p.y};
      return {dot(d, u), u.x * d.y - u.y * d.x};
    }
    float land(float x) const {
      const vec2 p = at(x, (z0 + z1) * .5f);
      return gTown.lift(p.x, p.y);
    }
    float deck(float x) const {
      if (!road) return gTown.lift(q.p.x, q.p.y);
      const vec2 p = at(x, 0);
      float best = 1e9f, y = 0;
      for (size_t i = 1; i < road->p.size(); i++) {
        const vec3 c = on(*road, i, p);
        if (const float d = len(vec2{c.x, c.z} - p); d < best) best = d, y = gTown.up(c, road->atop).y;
      }
      return y;
    }
    float lift(float x) const {
      const float a = fabsf(x);
      return a <= L ? deck(x) : lerp(deck(x < 0 ? -L : L), land(x < 0 ? -E : E), sat((a - L) / (E - L)));
    }
    void solid(Kit &k, float xa, float xb, float za, float zb, float lo, float hi, int surf) const {
      const float ya = CURB + lift(xa), yb = CURB + lift(xb);
      const vec2 c = at((xa + xb) * .5f, (za + zb) * .5f);
      k.solid(SOL_WEDGE, {c.x, 0, c.y}, {(xb - xa) * .5f + .03f, 0, (zb - za) * .5f}, q.yaw + (yb < ya ? PI : 0), std::min(ya, yb) + lo, std::min(ya, yb) + hi, std::max(ya, yb) + hi, surf);
    }
    bool walk(vec2 p) const {  // on it or before its ends
      const vec2 l = local({p.x, 0, p.y});
      return fabsf(l.x) < E + 1.5f && l.y > z0 - .3f && l.y < z1 + .2f;
    }
  };
  void townThings(const TownTile &t, bool fine) {
    for (auto &q : gTown.thing) {
      if (q.p.x < t.x0 || q.p.y < t.z0 || q.p.x >= t.x0 + Town::T || q.p.y >= t.z0 + Town::T) continue;
      const TownLook &k = gTown.looks[q.look];
      const std::string s = k.get("type");
      const mat4 X = mAt({q.p.x, CURB, q.p.y}, q.yaw);
      if (s == "railtruss") {
        townRailTruss(X, k, fine);
        continue;
      }
      const Mark from = mark();
      if (s == "plaza") {  // squares of exposed aggregate with pale stone bands
        if (!fine) continue;
        MB m = mb();
        m.X = X;
        const int n = (int)k.num("cols", 4), rows = (int)k.num("rows", 3);
        const float step = k.num("step", 4), w = step * n * .5f, d = step * rows * .5f;
        const auto slab = [&](float x, float z, float a, float b) {
          m.quad({x, .015f, b}, {a, .015f, b}, {a, .015f, z}, {x, .015f, z});
        };
        const Finish pale = S(0xcfc7b3, M_STONE, .87f, 0, .4f), stone = S(k.ink("col", 0x9b9081), M_STONE, .94f, 0, .5f);
        for (int i = 0; i <= n; i++) {
          const float x = i * step - w;
          m.st = pale;
          slab(x - .21f, -d - .21f, x + .21f, d + .21f);
          if (i < n)
            for (int j = 0; j <= rows; j++) {
              const float z = j * step - d;
              m.st = pale;
              slab(x + .21f, z - .21f, x + step - .21f, z + .21f);
              m.st = stone;
              if (j < rows) slab(x + .21f, z + .21f, x + step - .21f, z + step - .21f);
            }
        }
        drape(from);
        continue;
      }
      if (s == "treebed") {  // a circular stone seat round a tree already in the survey
        MB m = mb();
        m.X = X;
        const float r = k.num("r", 4.5f), h = k.num("h", .3f);
        m.st = S(0x8b806e, M_STONE, .9f, 0, .5f);
        m.cyl({0, -.1f, 0}, {0, h, 0}, r, r, 24);
        m.st = townGround(TC_GRASS);
        m.cyl({0, h, 0}, {0, h + .03f, 0}, r - .4f, r - .4f, 24);
        if (fine) {
          const float y = gTown.lift(q.p.x, q.p.y);
          solid(SOL_CYL, {q.p.x, 0, q.p.y}, {r, 0, r}, 0, y - .2f, y + CURB + h, y + CURB + h, SF_CONCRETE);
        }
        drape(from);
        continue;
      }
      if (s == "chain") {
        townChain(X, k, fine);
        continue;
      }
      const Finish P = S(k.ink("wall", 0xc0b8a4), M_STONE, .85f, 0, 1);
      if (s == "cenotaph") {  // stepped pylon with a tomb on top
        const float h = k.num("h", 11), w = k.num("w", 2.3f);
        for (int i = 0; i < 3; i++) lump(X, {-w - 2.4f + i * .7f, i * .28f, -w * .7f - 2.4f + i * .7f}, {w + 2.4f - i * .7f, (i + 1) * .28f, w * .7f + 2.4f - i * .7f}, P);
        static const float at[] = {0, .16f, .5f, .84f, .91f, 1}, in[] = {1.12f, 1, .92f, .84f, .7f, .55f};
        for (int i = 0; i < 5; i++) lump(X, {-w * in[i], .84f + at[i] * h, -w * .7f * in[i]}, {w * in[i], .84f + at[i + 1] * h, w * .7f * in[i]}, P);
        if (fine) {
          for (float e : {-1.f, 1.f}) {
            MB m = on(X, {0, 0, e * w * .7f}, {0, 0, e});
            m.st = S(0x4a5a50, M_METAL, .6f, 0, .2f);
            for (int i = -1; i < 2; i++) m.cyl({i * .8f, h * .2f, .2f}, {i * .8f, h * .55f, .3f}, .05f, .05f, 5);
          }
          lumpSolid(X, {-w * 1.12f, 0, -w * .8f}, {w * 1.12f, h, w * .8f}, SF_CONCRETE);
          lumpSolid(X, {-w - 2.4f, 0, -w * .7f - 2.4f}, {w + 2.4f, .28f, w * .7f + 2.4f}, SF_CONCRETE);
        }
      } else if (s == "statue") {  // figures of bronze on a high plinth
        const float h = k.num("h", 5);
        lump(X, {-2.4f, 0, -2.4f}, {2.4f, .4f, 2.4f}, P);
        lump(X, {-1.7f, .4f, -1.7f}, {1.7f, 1.1f, 1.7f}, P);
        lump(X, {-1.1f, 1.1f, -1.1f}, {1.1f, h, 1.1f}, P);
        lump(X, {-1.35f, h, -1.35f}, {1.35f, h + .3f, 1.35f}, P);
        MB m = mb();
        m.X = X;
        m.st = S(0x3c4a40, M_METAL, .5f, 0, .5f);
        const float y = h + .3f;
        for (float z : {-.16f, .16f}) m.cyl({0, y, z}, {0, y + .95f, z * .8f}, .12f, .15f, 8);
        m.cyl({0, y + .9f, 0}, {0, y + 1.55f, 0}, .24f, .3f, 10);
        m.ball({0, y + 1.85f, 0}, {.16f, .2f, .16f}, 10, 7);
        m.cyl({0, y + 1.5f, .28f}, {.35f, y + 1.1f, .4f}, .08f, .07f, 6);
        m.cyl({0, y + 1.5f, -.28f}, {.4f, y + 1.3f, -.2f}, .08f, .07f, 6);
        m.cyl({.42f, y, -.1f}, {.36f, y + 1.9f, -.25f}, .035f, .03f, 5);
        if (fine) lumpSolid(X, {-1.7f, 0, -1.7f}, {1.7f, h, 1.7f}, SF_CONCRETE);
      } else if (s == "bowstring") {  // two arched trusses beside the road, tied across the top where there is room
        const size_t v0 = mesh.v.size();
        const Bow w(q, k);
        const float L = q.len * .5f + k.num("over", 1), h = k.num("h", 6.5f), z0 = q.hw + .5f;
        const int n = std::max(6, (int)(L / 2.2f));
        const Finish F = S(k.ink("wall", 0x3f6a52), M_METAL, .6f, 0, .2f);
        auto y = [&](int i) {
          const float t = -1 + 2.f * i / n;
          return .1f + h * (1 - t * t);
        };
        auto x = [&](int i) { return -L + 2 * L * i / n; };
        MB m = mb();
        m.X = X;
        auto bar = [&](vec3 a, vec3 b, float r) {
          m.st = F;
          m.cyl(a, b, r, r, fine ? 6 : 4, false);
        };
        for (float z : {-z0, z0}) {
          for (int i = 0; i < n; i++) {
            for (float e : {-.16f, .16f}) bar({x(i), y(i), z + e}, {x(i + 1), y(i + 1), z + e}, .11f);
            if (i) bar({x(i), 0, z}, {x(i), y(i), z}, .08f);
            if (i && i + 1 < n) {
              bar({x(i), .1f, z}, {x(i + 1), y(i + 1), z}, .045f);
              bar({x(i), y(i), z}, {x(i + 1), .1f, z}, .045f);
            }
          }
          m.st = F;
          for (int i = 0; i < n; i++) {
            m.bbox({x(i), -.7f, z - .2f}, {x(i + 1), .15f, z + .2f});
            for (float r : {.55f, 1.0f}) m.bbox({x(i), r, z - .06f}, {x(i + 1), r + .12f, z + .06f});
          }
          for (int i = 0; fine && i < n; i++) w.solid(*this, x(i), x(i + 1), z - .2f, z + .2f, -.7f, 1.15f, SF_METAL);
        }
        {  // the walk outside the southern truss, on brackets, as far as the pavement at both ends
          const float a = w.z0, b = w.z1;
          auto at = [&](int i) { return i < 0 ? -w.E : i > n ? w.E : x(i); };
          for (int i = -1; i <= n; i++) {
            m.st = S(0x8d7a5e, M_WOOD, .85f);
            m.bbox({at(i), -.12f, a}, {at(i + 1), .02f, b});
            if (fine) w.solid(*this, at(i), at(i + 1), a, b, -.45f, .02f, SF_WOOD);
            if (i < 0) continue;
            m.st = F;
            m.bbox({x(i) - .07f, -.45f, a}, {x(i) + .07f, -.12f, b});
            m.bbox({x(i) - .035f, .02f, b - .07f}, {x(i) + .035f, 1.12f, b});
            if (i == n) break;
            for (float r : {.3f, .58f, .86f, 1.1f}) m.bbox({x(i), r, b - .06f}, {x(i + 1), r + .04f, b - .01f});
            if (fine) w.solid(*this, x(i), x(i + 1), b - .08f, b, -.45f, 1.14f, SF_METAL);
          }
        }
        for (int i = 1; i < n; i++)
          if (y(i) > 4.6f) {
            bar({x(i), y(i), -z0}, {x(i), y(i), z0}, .08f);
            if (i + 1 < n && y(i + 1) > 4.6f) bar({x(i), y(i), -z0}, {x(i + 1), y(i + 1), z0}, .04f), bar({x(i), y(i), z0}, {x(i + 1), y(i + 1), -z0}, .04f);
          }
        for (size_t v = v0; v < mesh.v.size(); v++) mesh.v[v].p.y += w.lift(w.local(mesh.v[v].p).x);
        continue;
      }
      if (s == "playground" || s == "skatepark") {
        townPlay(q, k, fine);
        continue;
      }
      if (s == "riversteps") {
        riverSteps(q.p, k, fine);
        continue;
      }
      if (s == "ground") continue;  // only colours the land, see playPits
      if (s == "yard") townYard(X, q, k, fine);
      if (s == "panes") townPanes(X, k, fine);
      if (s == "band") townBand(X, k, fine);
      if (s == "porch") townPorch(X, k, fine);
      if (s == "railcross") townRailCross(X, q, fine);
      if (s == "pad") townPad(k, fine);
      if (s == "court") townCourt(X, k, fine);
      if (s == "helipad") townHelipad(X, k, fine);
      // The new entrance has its own canopy and lettering.
      if ((s == "board" || s == "entrance") && Mall::nearby({-2266, -4642}) && len(q.p - vec2{-2266, -4642}) < 5) continue;
      if (s == "board") townBoard(X, k, fine);
      if (s == "patio") townPatio(X, k, fine);
      if (s == "entrance") townEntrance(X, k, fine);
      if (s == "gate") townGate(X, k, fine);
      if (s == "parkgate") townParkGate(X, k, fine);
      if (s == "garage") townGarage(X, k, fine);
      if (s == "watertower") townWaterTower(X, k, fine);
      raise(from, k.has("up") ? k.num("up", 0) : gTown.lift(q.p.x, q.p.y));  // up: of the building it belongs to
    }
  }
  // ---- names of streets, set from single letters: a town has thousands of names and the atlas no room for them ----
  inline static vec4 tLetter[96];
  static float letterW(char c) {  // of a bold grotesque, in heights of a line
    static const char *const s = "I1.'-FJLTEZSPVXY0234567890&ABCDHKNRUGOQMW ";
    static const float w[] = {.30f, .56f, .28f, .26f, .34f, .60f, .56f, .60f, .62f, .66f, .62f, .67f, .67f, .67f, .67f, .67f, .56f, .56f, .56f, .56f, .56f,
                              .56f, .56f, .56f, .56f, .56f, .72f, .72f, .72f, .72f, .72f, .72f, .72f, .72f, .72f, .72f, .78f, .78f, .78f, .84f, .94f, .30f};
    const char *p = strchr(s, c);
    return p && *p ? w[p - s] : .6f;
  }
  static float nameW(const std::string &s, float h) {
    float w = 0;
    for (char c : s) w += letterW(c) * h;
    return w;
  }
  // Green board with a white rim and a name on it, drawn on a wall frame: its middle at (x, y). Letters h high.
  static float nameBoard(MB &m, const std::string &s, float x, float y, float z, float h) {
    const float w = nameW(s, h) + h * .9f, H = h * 1.5f;
    m.st = S(0xe8ece8, M_PLAIN, .5f);
    m.bbox({x - w * .5f, y - H * .5f, z}, {x + w * .5f, y + H * .5f, z + .02f}, 0);
    m.st = S(gTown.ink("street_sign", 0x0c5c3a), M_PLAIN, .5f);
    m.bbox({x - w * .5f + h * .09f, y - H * .5f + h * .09f, z + .02f}, {x + w * .5f - h * .09f, y + H * .5f - h * .09f, z + .055f}, 16);
    float at = x - nameW(s, h) * .5f;
    for (char c : s) {
      const float q = letterW(c) * h;
      if (c > 32 && c < 127 && tLetter[c - 32].z > 0) decal(m, {at, y - h * .5f, z + .062f}, {q, 0, 0}, {0, h, 0}, tLetter[c - 32], .04f, {1, 1, 1});
      at += q;
    }
    return w;
  }
  static std::string streetBrief(int name) {
    std::string s = gTown.text(name);
    static const char *const K[][2] = {{" STREET", " ST"}, {" AVENUE", " AVE"}, {" ROAD", " RD"}, {" DRIVE", " DR"}, {" BOULEVARD", " BLVD"}, {" CRESCENT", " CRES"}, {" COURT", " CT"}, {" PLACE", " PL"}, {" LANE", " LANE"},
                                       {" NORTH", " N"}, {" SOUTH", " S"}, {" EAST", " E"}, {" WEST", " W"}};
    for (auto &k : K)
      if (const size_t i = s.find(k[0]); i != std::string::npos && (i + strlen(k[0]) == s.size() || s[i + strlen(k[0])] == ' ')) s.replace(i, strlen(k[0]), k[1]);
    return s;
  }
  // The road that meets another one at a junction under a different name, or 0.
  static int crossing(int node, int name) {
    for (int l : gMap.node[node].in)
      if (const int r = gMap.lane[l].road; r >= 0 && r < (int)gTown.road.size() && gTown.road[r].name && gTown.road[r].name != name) return gTown.road[r].name;
    return 0;
  }
  void townCorners(const TownTile &t) {  // a post with both names where streets meet without lights
    for (int id : gTown.roadsIn[(size_t)gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)]) {
      const TownRoad &r = gTown.road[id];
      if (!r.name || r.rank < 2 || r.high()) continue;
      for (int e = 0; e < 2; e++) {
        const int n = e ? r.n1 : r.n0;
        const Junction &j = gMap.node[n];
        if (j.signal || j.in.size() < 3 || j.p.x < t.x0 || j.p.z < t.z0 || j.p.x >= t.x0 + Town::T || j.p.z >= t.z0 + Town::T) continue;
        if (std::find(cornerDone.begin(), cornerDone.end(), n) != cornerDone.end()) continue;
        const int other = crossing(n, r.name);
        if (!other) continue;
        cornerDone.push_back(n);
        const vec3 d = norm(flat(e ? r.p[r.p.size() - 2] - r.p.back() : r.p[1] - r.p[0])), s{-d.z, 0, d.x};
        for (float o = 1; o < 7; o += .75f) {
          const vec3 p = j.p + d * (j.rx + .8f) + s * (r.hw + o);
          const TownClass k = gTown.at(p.x, p.z);
          if (Town::low(k) || k == TC_WATER || k == TC_BANK) continue;
          prop(PR_NAMEPOST, {p.x, CURB, p.z}, atan2f(d.z, d.x), (uint32_t)r.name | (uint32_t)other << 16);
          break;
        }
      }
    }
  }
  std::vector<int> cornerDone;
  // What is written on a prop, where the prop stands at the origin: names of streets by their numbers in the pack.
  static Mesh tagged(int kind, uint32_t tag) {
    Kit k;
    const int a = tag & 0xffff, b = tag >> 16;
    if (kind == PR_NAMEPOST)
      for (float f : {-1.f, 1.f}) {
        MB u = k.on(mAt({0, 0, 0}, 0), {0, 0, 0}, {0, 0, f}), v = k.on(mAt({0, 0, 0}, 0), {0, 0, 0}, {f, 0, 0});
        nameBoard(u, streetBrief(a), 0, 2.86f, .0f, .13f);
        nameBoard(v, streetBrief(b), 0, 2.62f, .0f, .13f);
      }
    if (kind == PR_SIGNAL || kind == PR_SIGNAL_B) {  // the street ahead, on the arm beside the head at its end
      const std::string s = streetBrief(a);
      for (float f : {1.f, -1.f}) {
        MB m = k.on(mAt({0, 0, 0}, 0), {0, 0, 0}, {0, 0, f});
        nameBoard(m, s, f * (5.7f - (nameW(s, .2f) + .18f) * .5f), 5.5f, .055f, .2f);
      }
    }
    if (isPole(kind) && (tag & 1)) {  // a transformer
      MB m = k.mb();
      m.st = S(0x9aa0a4, M_METAL, .5f, 0, .3f);
      m.cyl({0, 9.3f, .44f}, {0, 10.3f, .44f}, .28f, .28f, 10);
      m.cyl({.1f, 10.3f, .44f}, {.1f, 10.5f, .44f}, .04f, .03f, 5);
      m.bbox({-.05f, 9.5f, .1f}, {.05f, 10.1f, .2f});
    }
    if ((kind == PR_LAMP || isPoleLamp(kind)) && (tag & 2)) {
      // Shared by all the poles of a run. Both faces travel with the pole if it falls.
      MB m = k.mb();
      m.st = S(0x353839, M_METAL, .6f);
      for (float y : {4.32f, 5.95f}) m.box({.49f, y, 0}, {.51f, .022f, .025f});
      m.st = S(0x9f1e33, M_CLOTH, .9f);
      for (float s : {1.f, -1.f}) {
        const float a = .54f - s * .37f, b = .54f + s * .37f;
        m.quad({a, 4.32f, 0}, {b, 4.32f, 0}, {b, 5.95f, 0}, {a, 5.95f, 0});
      }
      m.st = S(0xe6dfce, M_CLOTH, .9f);
      m.box({.54f, 4.54f, 0}, {.37f, .16f, .008f});
      m.box({.54f, 5.81f, 0}, {.37f, .044f, .008f});
      m.box({.54f, 5.68f, 0}, {.37f, .018f, .008f});
    }
    if (kind == PR_SHELTER || kind == PR_SHELTER_B) {  // the poster in one end
      const float x = kind == PR_SHELTER ? 2 : 1.75f;
      MB m = k.mb();
      m.st = kind == PR_SHELTER ? S(0xa4aaac, M_METAL, .5f, 0, .4f) : S(0x1c1e20, M_METAL, .5f, 0, .3f);
      m.bbox({x - .06f, .4f, -.62f}, {x + .06f, 2.1f, .62f});
      for (int f = 0; f < 2; f++) {
        const float s = f ? -1.f : 1.f;
        if (const Ads::Ad *a = ads.of(tag, f)) k.sign({x + .065f * s, .47f, .55f * s}, {0, 0, -1.1f * s}, {0, 1.56f, 0}, a->uv, .18f, {1, 1, 1}, true);
        else m.st = S(0xd8d6ce, M_PLAIN, .6f, .05f), m.quad({x + .065f * s, .47f, .55f * s}, {x + .065f * s, .47f, -.55f * s}, {x + .065f * s, 2.03f, -.55f * s}, {x + .065f * s, 2.03f, .55f * s});
      }
    }
    if (isBoard(kind)) k.boardFaces(kind, tag);
    if (kind == PR_FORSALE) k.homeBoard((int)tag);
    if (kind == PR_PRICE) k.priceSign(Wrecks::house((int)tag - 1), {0, 0, 0}, {1, 0}, true);
    if (kind == PR_BOARD || kind == PR_BOARD_S) {
      const int t = (int)((tag - 1) >> 12);
      k.townBoard1(gTown.get(t % gTown.nx, t / gTown.nx).fixed[(tag - 1) & 4095]);
    }
    if (kind == PR_ROADSIGN) k.signFace((int)tag - 1);
    if (kind == PR_BUSPOLE && tag <= townStops().size() && townStops()[tag - 1].of >= 0) {  // number, name, routes
      const auto &s = transit.stop[townStops()[tag - 1].of];
      std::string r[3];  // in up to three lines
      for (size_t i = 0; i < s.routes.size(); i++) {
        std::string &l = r[std::min<size_t>(2, i / (s.routes.size() > 12 ? 6 : 4))];
        l += (l.empty() ? "" : "  ") + transit.route[s.routes[i]].no;
      }
      for (float f : {-1.f, 1.f}) {
        MB m = k.on(mAt({0, 0, 0}, 0), {0, 0, 0}, {f, 0, 0});
        m.st = S(0xf2f2ec, M_PLAIN, .5f);
        m.bbox({-.24f, 1.96f, .045f}, {.24f, 2.75f, .062f}, 0);
        m.st = S(0x1a3a9c, M_PLAIN, .5f);
        m.bbox({-.225f, 2.60f, .062f}, {.225f, 2.735f, .068f}, 0);
        shopName(m, "BUS", 0, 0, 2.668f, .072f, .3f, .09f, 0xffffff, .03f);
        if (s.code) shopName(m, fmt("%d", s.code).c_str(), 0, 0, 2.52f, .066f, .40f, .105f, 0x15131a, .02f);
        shopName(m, s.name.c_str(), 0, 0, 2.395f, .066f, .43f, .062f, 0x15131a, .02f);
        for (int i = 0; i < 3; i++)
          if (!r[i].empty()) shopName(m, r[i].c_str(), 0, 0, 2.27f - .105f * i, .066f, .42f, .085f, 0x1a3a9c, .02f, false);
      }
    }
    if (kind == PR_LAWNSIGN) {
      const Fascia f = shopLook(gTown.text(a), (char)b);
      for (float s : {-1.f, 1.f}) {
        MB m = k.on(mAt({0, 0, 0}, 0), {0, 0, 0}, {0, 0, s});
        m.st = S(f.bg, M_PLAIN, .6f);
        m.bbox({-.75f, .5f, 0}, {.75f, 1.38f, .03f}, 0);
        shopName(m, gTown.text(a), f.font, 0, .94f, .034f, 1.36f, .5f, f.fg, .02f);
      }
    }
    return std::move(k.mesh);
  }
  static void townSigns() {  // while the atlas is being painted
    if (gTown.on)
      for (const char *c = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.'-&"; *c; c++) {
        const char s[2] = {*c, 0};
        tLetter[*c - 32] = gAtlas.add((int)(letterW(*c) * 56), 56, [&](Paint &p) { p.text(s, F_HELV, 54, p.w * .5f, 28, 0xffffff, p.w - 2); });
      }
    if (gTown.on) paintTypes();
    for (auto &k : gTown.looks)
      if (k.has("sign"))
        k.sign = gAtlas.add(std::min(900, 40 + (int)strlen(k.get("sign")) * 54), 80, [&](Paint &p) {
          if (k.has("signbg")) p.all(k.ink("signbg", 0));
          p.text(k.get("sign"), F_HELV, 74, p.w * .5f, 40, k.ink("signcol", 0xf0ece0), p.w - 20);
        });
  }
