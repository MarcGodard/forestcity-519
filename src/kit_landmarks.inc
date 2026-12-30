  // ---- known buildings of a city pack: what tools/cities/<name>.json says about them, or a mapper's tags ----
  // Any volume:   facade  belfry (four clock faces) | curtain (all glass) | bands (rows of windows) | piers (upright ribs) | grid (single windows, "style" of M_FACADE) | columns | gothic | blank
  //               wall trim (colours) mat (brick stone plain metal ribbed) glass (tint of M_CURTAIN 0..6: teal bronze grey black green blue steel) pier pw pd (spacing, width, depth of ribs) sp out (share
  //               and depth of the wall between two floors) bal (0 none, 1 in pairs, 2 all round) rail slab (colours) G base (height, finish of the ground floor)
  //               roof (flat, peaks: "peak" metres up at the corners) cornice crenel parapet pyr (height of a pointed roof) spire copper (octagonal) sign signcol cyl (x,z,radius,foot,top,colour from the centre)
  //               gable (a pitched roof so high over the outline, parapet 0), dorm (dormers on each slope), dormw (width), dormrise (peak). seams (strips along a flat roof: how many) seamcol
  //               band (second colour, lower half of the wall between two floors) slot (blank only: width of one strip of glass up the middle of each wall), blankend (walls narrower than this are blank)
  //               fronts by compass bearing (show), or the main wall. gables (count above parapet), rise, coping, casing (colour around band windows), boards=none leaves the wall to the building sign.
  //               roundbay (width of paired windows under an arch on the top two floors), barrel (length of a glazed gallery from the left), fascia (colour of the shop band), awning (its projection)
  //               stairbays (glazed stair towers in place of arches on the main wall, numbered from one on the left)
  //               fasciaheight (height of a flat band), doorbay (one entrance, fraction of the front from the left), plinth (colour below the windows)
  //               endcrest (width of the rounded ends of the parapet), divider (spacing of walls between balconies on a continuous slab)
  //               garage tires: overhead doors and corner showroom at Hanford’s.
  //               inn main or bay: paired doors or projecting bays on Dundas. mast: height of a roof flagpole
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
  // Radial strokes for the Roman hours on the white dial.
  static void romanHours(MB &m, vec3 pin, float radius) {
    const char *hours[] = {"XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI"};
    for (int i = 0; i < 12; i++) {
      const float a = TAU * i / 12;
      const auto tick = [&](float r, float u) {
        return pin + vec3{r * sinf(a) + u * cosf(a), r * cosf(a) - u * sinf(a), 0} * radius;
      };
      const int n = (int)strlen(hours[i]);
      for (int j = 0; j < n; j++) {
        const float u = (j - (n - 1) * .5f) * .096f;
        const char c = hours[i][j];
        if (c == 'I') strip(m, tick(.71f, u), tick(.943f, u), {0, 0, 1}, .031f * radius);
        else for (float e : {-.041f, .041f}) strip(m, tick(.71f, u + (c == 'X' ? -e : 0)), tick(.943f, u + e), {0, 0, 1}, .025f * radius);
      }
    }
  }
  // Keep the dial in the town mesh. Only the hands turn, in the same
  // vertex shader for the street, its reflection and the shadow pass.
  static void clockHands(MB m, vec3 pin, float hour, float minute, float width) {
    m.st.mat = M_HAND;
    for (int j = 0; j < 2; ++j) {
      m.st.param = j / 255.f;  // one bit distinguishes the minute hand
      const float r = width * (j ? .35f : .5f), h = j ? minute : hour;
      const vec3 a{r, 0, 0}, b{0, h, 0};
      m.quadUV(pin - a, pin + a, pin + a + b, pin - a + b, {-r, 0, r, h});
      pin.z += .012f;
    }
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
  // One London Place. Six folded bays face Queens Avenue. At the
  // setback each runs up past a recessed window below the crown.
  static void londonPlaceGlass(MB &m, float w, float bottom, float top, float floorH, int seed, float peak, bool setback) {
    const Finish edge = S(0x8a9eac,M_METAL,.45f), dark = S(0x293947,M_METAL,.38f);
    const float bay = 4.72f, end = (w - 6*bay)*.5f;
    auto panel = [&](float x, float z, float r, float d, float right, float left) {
      const float span = std::max(1.f,roundf((r-x)/1.6f))*1.6f;
      const float y = 7.8f + (top-bottom)*3.9f/floorH;
      const float u = (seed%60)*64.f;
      m.st = S(0x6a7478,M_CURTAIN,.9f,0,5/8.f);
      m.quadUV({x,bottom,z},{r,bottom,d},{r,top,d},{x,top,z},{u,7.8f,u+span,y});
      if (peak>0) {
        const float a = top+left, b = top+right;
        const vec3 normal = norm(vec3{z-d,0,r-x});
        const uint32_t i = m.vert({x,top,z},normal,{u,y});
        m.vert({r,top,d},normal,{u+span,y});
        m.vert({r,b,d},normal,{u+span,y+right});
        m.vert({x,a,z},normal,{u,y+left});
        m.tri(i,i+1,i+2);
        m.tri(i,i+2,i+3);
        m.st = edge;
        m.cyl({x,a,z},{r,b,d},.052f,.052f,5);
      }
      m.st = edge;
      m.box({x,(top+left+bottom)*.5f,z},{.056f,(top+left-bottom)*.5f,.067f});
    };
    if (!setback) {
      panel(0,0,end,0,.44f*peak,peak);
      panel(w-end,0,w,0,peak,.44f*peak);
    } else {
      glassWall(m,0,end,bottom,top,.08f,5,0,floorH,seed%60);
      glassWall(m,w-end,w,bottom,top,.08f,5,0,floorH,seed%60);
    }
    for (int i=0; i<6; ++i) {
      const float x = end+i*bay, r = x+bay;
      if (setback) {
        m.st = dark;
        m.box({x+bay*.5f,top*.5f,.015f},{bay*.5f,top*.5f,.023f});
        m.st = edge;
        m.box({x+bay*.5f,top-.07f,.36f},{bay*.5f,.071f,.38f});
        m.box({x+bay*.5f,.095f,.36f},{bay*.5f,.096f,.38f});
        for (int j=1; j<4; ++j)
          m.box({x+j*bay*.25f,top*.5f,.061f},{.037f,top*.5f,.048f});
      }
      panel(x,0,x+.69f,.72f,.28f*peak,.44f*peak);
      if (!setback) panel(x+.69f,.72f,r-.69f,.72f,.28f*peak,.28f*peak);
      panel(r-.69f,.72f,r,0,.44f*peak,.28f*peak);
      if (setback) {
        for (float t : {x+.69f,r-.69f}) {
          m.st = dark;
          m.box({t,top*.5f,.44f},{.056f,top*.5f,.28f});
        }
      } else {
        m.st = edge;
        for (float y : {bottom,top})
          m.box({x+bay*.5f,y,.35f},{bay*.5f,.053f,.37f});
      }
    }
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
    if (k.has("olp")) {
      const bool recess = s == "blank" && H < 2.9f;
      if (w > 34) return londonPlaceGlass(m,w,G,H,recess ? 4.f : f,seed,k.num("peak",0),recess);
      if (recess) return glassWall(m,0,w,0,H,.03f,tint,0,4,seed%60);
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
  // University College. The stone entrance projects in front of the tower on the lawn side.
  static void collegeWall(MB &m, float w, float h, const TownLook &k, bool east, bool fine) {
    const float c = w * .5f;
    const Finish stone = S(k.ink("stone", 0xa59e8d), M_STONE, .84f, 0, 1), dark = S(0x232429, M_PLAIN, .65f);
    const auto sash = [&](float x, float y, float width, float height) {
      m.st = stone;
      flatWall(m, x - width * .5f - .11f, x + width * .5f + .11f, y - .12f, y + height + .13f, .06f);
      m.st = leaded();
      flatWall(m, x - width * .5f, x + width * .5f, y, y + height, .1f);
      if (!fine) return;
      m.st = stone;
      for (float d : {-1.f, 1.f}) m.box({x + d * width / 6, y + .5f * height, .13f}, {.045f, .5f * height, .045f});
      m.box({x, y + .72f * height, .13f}, {width * .5f, .045f, .045f});
    };
    if (k.is("college", "tower")) {
      for (float s : {-1.f, 1.f}) {
        const float x = c + 1.84f * s, edge = c + (c - .74f) * s;
        arch(m, x, h - 11, 3.64f, 7.6f, .08f, stone, false, 10);
        arch(m, x, h - 10.81f, 3.13f, 7.02f, .13f, dark, false, 10);
        m.st = townMat(k, k.ink("wall", 0x716e66));
        m.bbox({edge - .84f, 0, -.18f}, {edge + .84f, h + 2.6f, .52f}, 16);
        m.st = stone;
        for (float y : {h - 11.3f, h - 3.1f, h + 2.56f}) m.box({edge, y, .25f}, {.91f, .11f, .43f});
        if (fine) {
          m.box({x, h - 8, .23f}, {.09f, 2.85f, .1f});
          for (float dx : {-.76f, .76f}) {
            strut(m, {x + dx, h - 5.95f, .2f}, {x, h - 4.66f, .2f}, .13f, .15f);
            strut(m, {x + dx, h - 5.95f, .2f}, {x + 2 * dx, h - 5.95f, .2f}, .13f, .15f);
          }
        }
      }
      m.st = stone;
      for (float y : {h - 11.4f, h - 3}) m.box({c, y, .1f}, {c, .14f, .19f});
      for (float y : {17.15f, 20.f, 22.85f}) sash(c, y, .63f, 1.42f);
      if (fine) {
        m.st = stone;
        m.cyl({c, h - 12, .29f}, {c, h + 2.58f, .29f}, .16f, .16f, 8);
        for (float y : {h - 11.35f, h - 3, h + 2.5f})
          m.cyl({c, y, .29f}, {c, y + .26f, .29f}, .29f, .26f, 8);
      }
      if (east) {
        m.st = townMat(k, k.ink("wall", 0x716e66));
        m.cyl({w, 0, 0}, {w, h + 3.3f, 0}, 1.64f, 1.64f, 10);
        m.st = stone;
        for (float y : {h - 11, h - 3, h + 2, h + 3.3f}) m.cyl({w, y, 0}, {w, y + .23f, 0}, 1.77f, 1.77f, 10);
        if (fine) {
          for (float y : {20.f, h - 5.6f}) {
            m.st = stone;
            flatWall(m, w - .35f, w + .35f, y, y + 1.53f, 1.66f);
            m.st = leaded();
            flatWall(m, w - .19f, w + .19f, y + .1f, y + 1.41f, 1.69f);
          }
          m.st = stone;
          for (int j = 0; j < 12; j++) {
            const float x = w + 1.64f * cosf(j * PI / 6), z = 1.64f * sinf(j * PI / 6);
            m.cyl({x, h - 2.92f, z}, {x, h + .48f, z}, .12f, .13f, 6);
          }
        }
        for (int i = 0; i < 8; i++) m.box({w + 1.36f * cosf(i * PI / 4), h + 3.82f, 1.36f * sinf(i * PI / 4)}, {.31f, .31f, .31f});
      }
      return;
    }
    if (east && w > 10 && w < 11) {
      m.st = stone;
      m.bbox({.18f, 0, 0}, {w - .18f, 7.6f, .72f}, 16);
      m.box({c, 7.72f, .5f}, {c + .1f, .18f, .58f});
      for (int i = 0; i < 6; i++)
        arch(m, c, 0, 6.6f - i * .48f, 6.82f - i * .29f, .76f + i * .03f, i == 5 ? dark : S(i % 2 ? 0x675f54 : 0xbdb5a6, M_STONE, .8f), false, 10);
      for (float dx : {-4.05f, 4.05f}) arch(m, c + dx, 1.35f, .86f, 4.15f, .77f, S(0x57524a, M_STONE, .9f));
      // University College, the doors deep in the arch and the landing before them.
      if (fine) {
        m.st = S(0x382e29, M_WOOD, .82f);
        flatWall(m, c - 1.45f, c + 1.45f, .2f, 3.44f, .94f);
        for (float dx : {-1.45f, 0.f, 1.45f}) m.box({c + dx, 1.84f, .97f}, {.07f, 1.62f, .07f});
        for (float y : {.36f, 1.21f, 3.41f}) m.box({c, y, .97f}, {1.5f, .08f, .07f});
        for (float d : {-1.f, 1.f}) {
          m.st = S(0x1b2022, M_PLAIN, .18f);
          flatWall(m, c + .72f * d - .5f, c + .72f * d + .5f, 1.35f, 3.26f, .96f);
          m.st = S(0x9d8051, M_METAL, .42f);
          m.box({c + .18f * d, 1.36f, 1.04f}, {.03f, .23f, .04f});
        }
      }
      m.st = stone;
      m.bbox({c - 2.1f, -.86f, .91f}, {c + 2.1f, .22f, 1.73f}, 0);
      m.bbox({c - 2.32f, -.86f, 1.73f}, {c + 2.32f, .11f, 2.06f}, 0);
      sash(c, 8.45f, 4.75f, 4.18f);
      if (fine) {
        m.st = stone;
        // The shallow stone balcony above the arch.
        m.bbox({c - 3.2f, 7.17f, .69f}, {c + 3.2f, 8.23f, 1.27f}, 16);
        for (float y : {7.2f, 8.25f}) m.box({c, y, 1.24f}, {3.32f, .08f, .18f});
        for (int j = -8; j <= 8; j++)
          if (abs(j) > 1) arch(m, c + .37f * j, 7.38f, .23f, .59f, 1.29f, S(0x645d54, M_STONE, .88f));
        m.st = stone;
        m.box({c, 7.72f, 1.34f}, {.46f, .39f, .1f});
        for (int i = -3; i <= 3; i++) {
          const float x = c + .38f * i;
          const float y = 3.52f + sqrtf(1.95f * 1.95f - (x - c) * (x - c));
          m.bbox({x - .035f, 3.5f, .94f}, {x + .035f, y, .98f}, 16);
        }
      }
      m.st = stone;
      m.box({c, 13.25f, .09f}, {c, .17f, .24f});
      return;
    }
    const int n = (int)roundf(w / 4.05f);
    if (!n) return;
    for (int i = 0; i < n; i++) {
      const float pitch = w / n, x = (i + .5f) * pitch, a = pitch * .61f;
      sash(x, .48f, a, 1.52f), sash(x, 3.38f, a, 2.47f);
      if (east && w > 17) {
        arch(m, x, 7, pitch * .86f, 7.86f, .08f, stone, false, 10);
        arch(m, x, 7.15f, pitch * .75f, 7.34f, .12f, leaded(), false, 10);
        m.st = stone;
        m.box({x, 9.77f, .17f}, {pitch * .4f, .12f, .12f});
        if (fine) for (int j = -1; j <= 1; j++) {
          const float u = x + j * pitch * .19f;
          m.box({u, 10.4f, .16f}, {.05f, 3.28f, .08f});
          for (float d : {-.36f, .36f}) strut(m, {u, 12.12f, .19f}, {u + d, 12.73f, .19f}, .09f, .08f);
        }
        const float p = i * pitch;
        m.box({p, 11.74f, .16f}, {.16f, 4.9f, .24f});
        m.cyl({p, 16.6f, .16f}, {p, 17.52f, .16f}, .32f, .03f, 6);
      } else sash(x, 8.2f, a, 2.28f), sash(x, 12.35f, a, 2.4f);
    }
    m.st = stone;
    for (float y : {2.5f, 6.5f}) m.box({c, y, .06f}, {c, .1f, .15f});
  }
  // Dundas Street. A pair of doors and a gable between the two projecting bays.
  void innWall(MB &m, const TownLook &k, float w, float h, bool fine) {
    const Finish brick = townMat(k, k.ink("wall", 0xc4a66a)), trim = S(0xebe7dd, M_WOOD, .72f), wood = S(0x493026, M_WOOD, .8f);
    const Finish roof = S(k.ink("roofcol", 0x60554e), M_ROOF, .88f);
    const float c = w * .5f;
    const auto sash = [&](float x, float y, float a, float b, int cell) {
      m.st = trim;
      m.box({x, y + b * .5f, .055f}, {a + .076f, b * .5f + .09f, .08f});
      m.box({x, y, .09f}, {a + .13f, .08f, .14f});
      m.st = S(0xffffff, M_WINDOW, .14f);
      const float u = 3.1f * cell + 1.55f;
      m.quadUV({x - a, y, .144f}, {x + a, y, .144f}, {x + a, y + b, .144f}, {x - a, y + b, .144f}, {u - a, .35f, u + a, b + .35f});
      m.st = trim;
      if (fine) m.box({x, y + b * .38f, .15f}, {a, .031f, .025f});
    };
    if (k.is("inn", "bay")) {
      for (float s : {-1.f, 1.f}) sash(c + s * .8f, .88f, .54f, 1.89f, s < 0 ? 7 : 9);
      m.st = roof;
      m.bbox({-.13f, h - .08f, -1.34f}, {w + .13f, h + .09f, .27f}, 0);
      m.quad({-.13f, h, .26f}, {w + .13f, h, .26f}, {w - .25f, h + .48f, -.23f}, {.25f, h + .48f, -.23f});
      m.bbox({.25f, h, -1.34f}, {w - .25f, h + .48f, -.23f}, 0);
      m.st = S(0xb96825, M_WOOD, .7f);
      m.bbox({0, h - .19f, 0}, {w, h - .08f, .2f}, 0);
      return;
    }
    for (float x : {c - 4.8f, c - 1.27f, c + 1.27f, c + 4.8f}) {
      sash(x, 4.72f, .55f, 1.86f, (int)(x * 3));
      m.st = S(0xdac89e, M_STONE, .8f);
      bow(m, x, 6.62f, 1.34f, .13f, .15f, .18f);
    }
    // Eaves, paired brackets and the fretwork beneath the peak.
    m.st = trim;
    m.bbox({-.25f, h - .18f, -.08f}, {w + .25f, h, .33f}, 0);
    if (fine) for (float x : {.4f, c - 5.9f, c - 3.f, c + 3.f, c + 5.9f, w - .4f})
      for (float dx : {-.1f, .1f}) strut(m, {x + dx, h - .54f, 0}, {x + dx, h - .15f, .29f}, .07f, .07f);
    const vec3 a{c - 2.55f, h + 1.42f, .41f}, b{c + 2.55f, h + 1.42f, .41f}, p{c, h + 4.44f, .41f}, back{0, 0, -10};
    m.st = brick;
    m.bbox({c - 2.32f, h - .23f, -5}, {c + 2.32f, h + 1.59f, .04f}, 4);
    m.quad({a.x, a.y, .04f}, {b.x, b.y, .04f}, {p.x, p.y, .04f}, {p.x, p.y, .04f});
    m.st = roof;
    m.quad(a, p, p + back, a + back), m.quad(p, b, b + back, p + back);
    m.quad(b + back, a + back, p + back, p + back);
    m.st = trim;
    strut(m, a, p, .18f, .21f), strut(m, p, b, .18f, .21f);
    m.box({c, h + 2.08f, .48f}, {2, .085f, .09f});
    if (fine) for (int i = -3; i <= 3; i++)
      strut(m, {c, h + 2.08f, .48f}, lerp(p, i < 0 ? a : b, .19f + abs(i) * .14f), .09f, .1f);
    for (float s : {-1.f, 1.f}) {
      sash(c + s, h + .13f, .59f, 1.79f, s < 0 ? 4 : 11);
      const float x = c + s * 1.15f;
      m.st = trim;
      m.box({x, 2.15f, .06f}, {.86f, 1.49f, .08f});
      m.st = wood;
      m.box({x, 2.15f, .15f}, {.75f, 1.38f, .04f});
      m.st = S(0x25282b, M_PLAIN, .18f);
      m.box({x, 3.29f, .2f}, {.69f, .19f, .02f});
      for (float dx : {-.34f, .34f}) {
        m.box({x + dx, 2.39f, .2f}, {.29f, .58f, .02f});
        m.box({x + dx, 1.32f, .2f}, {.26f, .32f, .02f});
      }
    }
    m.st = wood;
    for (int i = 0; i < 5; i++) {
      const vec3 lo{c - 2.1f, 0, i ? 1.05f + (i - 1) * .3f : 0}, hi{c + 2.1f, .8f - i * .16f, 1.05f + i * .3f};
      m.bbox(lo, hi, 4);
      if (fine) hold(m, lo, hi, SF_BRICK, false);
    }
    for (float x : {c - 2.06f, c + 2.06f}) {
      strut(m, {x, 1.83f, .06f}, {x, 1.83f, 1.05f}, .1f, .1f);
      strut(m, {x, 1.83f, 1.05f}, {x, 1.16f, 2.25f}, .1f, .1f);
      for (int j = 0; j <= 10; j++) m.box({x, 1.29f - .13f * std::max(0, j - 5), .05f + j * .22f}, {.04f, .55f, .04f});
    }
  }
  // Hyland Cinema on Wharncliffe. Two angled boards meet at the film reel.
  // Leave the changeable rows clear between the name and the permanent web address.
  static void hylandFront(MB &m, float w, float H, bool fine) {
    const Finish navy = S(0x1d2d50, M_PLAIN, .47f), tile = S(0xd8d9d0, M_STONE, .8f, 0, .5f),
                 glass = S(0x262631, M_PLAIN, .18f), ivory = S(0xe6e2d0, M_PLAIN, .68f, .26f);
    const float c = w * .53f;
    m.st = S(0x877568, M_BRICK, .92f, 0, 1);
    flatWall(m, 0, w, 3.4f, H);
    m.st = tile;
    flatWall(m, 0, w, -1, 3.4f);
    m.st = navy;
    flatWall(m, w * .49f, w * .63f, 0, 3.41f, .04f);
    // Framed display case, without a dated film poster.
    const float centre = w * .56f;
    m.st = tile;
    flatWall(m, centre - .75f, centre + .75f, .76f, 2.63f, .085f);
    m.st = glass;
    flatWall(m, centre - .67f, centre + .67f, .84f, 2.55f, .10f);
    flatWall(m, 0, w, -.18f, .14f, .06f);
    m.st = S(0xc3a465, M_STONE, .8f, 0, .5f);
    flatWall(m, w * .8f, w * .94f, 0, 3.41f, .045f);
    m.st = navy;
    flatWall(m, w * .8f, w * .876f, -.05f, 2.52f, .08f);
    m.st = glass;
    flatWall(m, w * .81f, w * .864f, 0, 2.46f, .1f);
    for (float x : {w * .212f, w * .804f}) {
      m.st = navy;
      flatWall(m, x - .74f, x + .74f, 4.41f, 6.24f, .06f);
      m.st = S(x < c ? 0xb8b6ac : 0x655f55, M_PLAIN, .32f);
      flatWall(m, x - .66f, x + .66f, 4.47f, 6.17f, .085f);
      m.st = navy;
      m.box({x, 4.39f, .1f}, {.83f, .075f, .12f});
    }
    m.st = navy;
    m.bbox({w * .071f, 2.86f, 0}, {w * .322f, 3.18f, .86f}, 16);
    const float a = w * .08f, bay = w * .047f;
    for (int j = 0; j < 5; j++) {
      const float x = a + j * bay;
      m.st = tile;
      flatWall(m, x, x + bay, -.13f, 2.86f, .09f);
      m.st = glass;
      flatWall(m, x + .065f, x + bay - .065f, .19f, 2.58f, .12f);
      m.st = navy;
      flatWall(m, x + .06f, x + bay - .06f, 1.19f, 1.51f, .15f);
      if (fine) {
        m.st = S(0x978c70, M_PLAIN, .69f);
        flatWall(m, x + .105f, x + bay - .105f, .25f, 1.14f, .14f);
        m.st = S(0xaca99e, M_PLAIN, .23f);
        m.bbox({x + .12f, 1.22f, .16f}, {x + bay - .12f, 1.28f, .21f}, 0);
      }
      if (fine && j == 2) shopName(m, "240", 1, x + bay * .5f, 1.73f, .14f, .52f, .19f, 0xf0efe6);
    }
    const float half = w * .04f, reach = w * .18f, depth = 1.52f, length = hypotf(reach, depth);
    m.st = navy;
    m.bbox({c - half, 3.45f, 0}, {c + half, 6.79f, 1.87f}, 16);
    m.st = ivory;
    flatWall(m, c - half + .08f, c + half - .08f, 3.55f, 6.69f, 1.90f);
    disc(m, c, 6.03f, .39f, 1.93f, navy);
    if (fine) for (int j = 0; j < 5; j++)
      disc(m, c + .23f * cosf(TAU * j / 5), 6.03f + .23f * sinf(TAU * j / 5), .083f, 1.95f, ivory, 8);
    m.st = navy;
    for (int j = 0; j < 16; j++) {
      const auto edge = [&](int n) { return vec3{c + .36f * cosf(n * PI / 8), 5.99f - .135f * n, 1.93f}; };
      const vec3 d = norm(edge(j + 1) - edge(j)) * .035f;
      strip(m, edge(j) - d, edge(j + 1) + d, {0, 0, 1}, .18f);
    }
    for (float s : {-1.f, 1.f}) {
      MB b = m;
      b.X = m.X * mAt({c + s * (half + reach * .5f), 0, 1.87f - depth * .5f}, -s * atan2f(depth, reach));
      const float r = length * .5f;
      b.st = navy;
      b.bbox({-r, 3.45f, -.32f}, {r, 6.79f, 0}, 0);
      b.st = S(0x434048, M_PLAIN, .48f);
      flatWall(b, -r + .09f, r - .09f, 5.43f, 6.7f, .03f);
      b.st = ivory;
      flatWall(b, -r + .09f, r - .09f, 3.56f, 5.33f, .03f);
      b.st = navy;
      for (int j = 1; j <= 3; j++) {
        const float y = 3.56f + j * .44f;
        flatWall(b, -r, r, y, y + .032f, .055f);
      }
      shopName(b, "Hyland", 4, 0, 6.19f, .095f, length * .81f, .64f, 0xca3038, .33f);
      if (fine) {
        shopName(b, "CINEMA", 2, r * .58f, 5.63f, .09f, r * .55f, .21f, 0xff7272, .2f);
        shopName(b, "WWW.HYLANDCINEMA.COM", 2, 0, 3.78f, .08f, length - .48f, .3f, 0x912627);
        m.st = navy;
        strut(m, {c + s * half, 6.74f, 1.82f}, {c + s * 1.88f, 7.27f, 0}, .058f, .06f);
      }
    }
  }
  static void libraryPane(MB &m, float x0, float x1, float y0, float y1, float z, float centre, float sill) {
    const float u = (56 + 12) * 25.2f + 9.9f - centre;
    m.st = S(0xffffff, M_SHOPWIN, .1f);
    m.quadUV({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}, {u + x0, y0 - sill, u + x1, y1 - sill});
  }
  // Central Library on Dundas. The entrance is below a curved curtain
  // wall. Its two brick piers stop well short of the silver roof.
  static void centralLibrary(MB &m, float w, float H, bool fine, int seed) {
    const Finish concrete = S(0xb4afa6, M_STONE, .91f, 0, .44f), brick = S(0x83513b, M_BRICK, .89f, 0, .98f),
                 frame = S(0xbabfc2, M_METAL, .39f, 0, .47f), dark = S(0x333940, M_METAL, .56f, 0, .52f),
                 roof = S(0x747c80, M_METAL, .54f, 0, .45f);
    const float c = w * .5f;
    m.st = concrete;
    flatWall(m, 0, w, -1, H);
    // Repeated glazed bays beyond the entrance.
    for (float s : {-1.f, 1.f}) {
      const int n = std::max(1, (int)roundf((c - 6) / 6));
      const float step = (c - 6) / n;
      for (int j = 0; j < n; j++) {
        const float x = c + s * (6 + step * (j + .5f)), r = step * .5f - .46f;
        glassWall(m, x - r, x + r, .6f, 3.1f, .035f, 3, 0, 3.6f, seed % 60 + j);
        glassWall(m, x - r, x + r, 3.74f, H - 1.5f, .07f, 3, 3.74f, (H - 5.24f) / 3, seed % 60 + j);
        m.st = frame;
        for (float y : {3.7f, H - 1.46f}) m.box({x, y, .15f}, {r + .08f, .105f, .23f});
        if (fine) {
          for (int k = 0; k <= 3; k++)
            m.box({x - r + k * r * 2 / 3, H * .5f + 1.1f, .14f}, {.035f, H * .5f - 2.57f, .054f});
          for (int k = 1; k < 12; k++)
            m.box({x, 3.74f + k * (H - 5.24f) / 12, .13f}, {r, .031f, .038f});
        }
      }
      const float x = c + s * 4.05f;
      m.st = brick;
      m.box({x, (H + 3.5f) * .5f, .23f}, {1.35f, (H - 7.5f) * .5f, .27f});
      if (fine) for (float y : {6.7f, H - 3.74f}) {
        m.st = frame;
        m.box({x, y, .52f}, {.13f, .16f, .06f});
        strut(m, {x, y, .54f}, {x, y + .14f, .91f}, .045f, .045f);
      }
      m.st = concrete;
      for (float y : {5.48f, H - 1.99f}) m.box({x, y, .26f}, {1.4f, .082f, .32f});
      m.st = frame;
      m.box({c + s * 5.79f, H * .5f + 2.17f, .17f}, {.074f, H * .5f - 1.15f, .11f});
    }
    // Eight narrow glass doors, the name in two lines under the canopy.
    m.st = dark;
    flatWall(m, c - 5, c + 5, -.1f, 2.86f, .061f);
    for (int j = 0; j < 8; j++) {
      const float x = c + (j - 3.5f) * 1.21f;
      m.st = frame;
      flatWall(m, x - .6f, x + .6f, .02f, 2.23f, .087f);
      libraryPane(m, x - .535f, x + .535f, .15f, 2.12f, .10f, c, 0);
      if (fine) {
        m.st = frame;
        m.box({x, 1.02f, .129f}, {.52f, .023f, .021f});
        m.box({x + (j % 2 ? -.455f : .455f), .98f, .158f}, {.023f, .29f, .031f});
      }
    }
    m.st = concrete;
    m.bbox({c - 4, 2.23f, 0}, {c + 4, 3.16f, .22f}, 0);
    shopName(m, "LONDON PUBLIC LIBRARY", 2, c, 2.85f, .238f, 5.94f, .35f, 0x222428, 0, false);
    if (fine) shopName(m, "CENTRAL LIBRARY", 2, c, 2.47f, .239f, 2.6f, .185f, 0x222428, 0, false);
    m.st = S(0x567c7a, M_METAL, .34f, 0, .47f);
    m.box({c, 3.29f, .93f}, {5.78f, .075f, 1.05f});
    m.st = dark;
    for (int j = -5; j <= 5; j++)
      strut(m, {c + j, 3.12f, .09f}, {c + j * 1.13f, 3.27f, 2.03f}, .065f, .12f);
    // Horizontal courses of blue glass alternate with darker spandrels.
    const auto rim = [&](int j, float y, float r, float d) {
      const float a = (j - 6) * .213f;
      return vec3{c + r * sinf(a), y, d * (cosf(a) - .287f) + .16f};
    };
    for (int i = 0; i < 12; ++i) {
      const auto at = [&](int j, float y) { return rim(j, y, 4.05f, 2.53f); };
      const auto cap = [&](int j, float y) { return rim(j, y, 6.04f, 4.05f); };
      const int rows = fine ? 17 : 5;
      for (int j = 0; j < rows; ++j) {
        const float y = lerp(4.98f, H + .94f, (float)j / rows), top = lerp(4.98f, H + .94f, (j + 1.f) / rows);
        const bool band = j % 7 == 4 || j % 7 == 5;
        m.st = S(band ? 0x233443 : i < 4 ? 0x3a5865 : i < 7 ? 0x294853 : 0x527686, M_METAL, .2f, 0, .48f);
        m.quad(at(i, y), at(i + 1, y), at(i + 1, top), at(i, top));
        m.st = frame;
        strut(m, at(i, y), at(i + 1, y), .086f, .076f);
      }
      m.st = frame;
      strut(m, at(i, 5), at(i, H + .95f), .078f, .084f);
      m.st = concrete;
      m.quad(at(i, 3.4f), at(i + 1, 3.4f), at(i + 1, 5.05f), at(i, 5.05f));
      m.st = roof;
      m.quad(cap(i, H + 1), cap(i + 1, H + 1), cap(i + 1, H + 1.25f), cap(i, H + 1.25f));
      const vec3 centre{c, H + 1, 0};
      m.quad(centre, cap(i + 1, H + 1), cap(i, H + 1), centre);
      m.quad(centre, cap(i, H + 1.25f), cap(i + 1, H + 1.25f), centre);
      if (fine) {
        m.st = dark;
        strut(m, at(i, H + .97f), cap(i, H + .97f), .025f, .029f);
      }
    }
  }
  // Hanford's. The shop wraps round the corner from York onto Ridout.
  // The eight overhead doors are on the long wall facing York.
  static void tireShop(MB &m, float w, float H, bool bays, bool corner, bool fine) {
    const Finish silver = S(0xaaa7a3, M_METAL, .52f), grey = S(0x79777a, M_METAL, .5f),
                 black = S(0x252326, M_PLAIN, .81f), glass = S(0x243037, M_PLAIN, .19f),
                 white = S(0xe3e1dd, M_PLAIN, .61f), red = S(0x801d23, M_PLAIN, .64f);
    m.st = red;
    flatWall(m, 0, w, 0, H, .012f);
    m.st = S(0x928c83, M_STONE, .89f);
    flatWall(m, 0, w, -1.2f, .035f, .024f);
    const float top = H - 1.44f, left = corner ? w * .33f : 0;
    m.st = black;
    m.bbox({-.14f, top - .09f, 0}, {w + .14f, H + .1f, .37f}, 16);
    m.st = grey;
    m.bbox({-.12f, top, .362f}, {w + .12f, H, .415f});
    if (bays) {
      const float pitch = (w - 1.3f) / 8;
      shopName(m, "HANFORD'S", 2, w * .214f, H - .69f, .45f, w * .23f, .8f, 0xac161d);
      shopName(m, "Tire & Automotive Centre", 8, w * .575f, H - .69f, .45f, w * .45f, .8f, 0xac161d, .03f, false);
      m.st = black;
      flatWall(m, .52f, w - .23f, -.79f, top, .033f);
      for (int j = 0; j < 8; ++j) {
        const float x = .6f + j * pitch, r = x + pitch - .17f;
        m.st = silver;
        flatWall(m, x, r, -.81f, top - .13f, .08f);
        m.st = glass;
        flatWall(m, x + .08f, r - .08f, 1.31f, 2.38f, .11f);
        if (!fine) continue;
        m.st = grey;
        for (int i = 1; i < 4; ++i) {
          const float u = lerp(x, r, i * .25f);
          flatWall(m, u - .023f, u + .023f, 1.31f, 2.38f, .129f);
        }
        for (float y : {.64f, 1.85f, 2.93f, 3.5f}) flatWall(m, x, r, y, y + .035f, .137f);
        m.st = black;
        flatWall(m, x + .44f, x + .62f, .56f, .65f, .15f);
      }
      return;
    }
    if (corner) {
      m.st = white;
      flatWall(m, .11f * w, .9f * w, top + .06f, H - .06f, .43f);
      shopName(m, "TIRES & BRAKES", 0, w * .5f, H - .71f, .45f, w * .7f, .75f, 0x201f24);
      m.st = white;
      m.bbox({.18f, 2.83f, .04f}, {left - .19f, 3.93f, .19f});
      shopName(m, "HANFORD'S", 2, left * .5f, 3.49f, .218f, left - .61f, .49f, 0x211e20);
      shopName(m, "TIRE & SERVICE", 0, left * .5f, 3.05f, .218f, left - .77f, .2f, 0x211e20, .04f, false);
    } else shopName(m, "HANFORD'S TIRE", 2, w * .5f, H - .7f, .45f, w * .72f, .9f, 0xa4101a);
    const int n = corner ? 3 : 6;
    for (int i = 0; i < n; ++i) {
      const float x = lerp(left, w, (float)i / n), r = lerp(left, w, (i + 1.f) / n);
      const float c = (x + r) * .5f, y = top - 1.67f;
      const bool door = corner && !i;
      m.st = silver;
      flatWall(m, x, r, -.70f, top, .052f);
      m.st = glass;
      flatWall(m, x + .055f, r - .055f, door ? .09f : .37f, y, .073f);
      if (fine) {
        m.st = S(0x364249, M_PLAIN, .29f);
        flatWall(m, x + .064f, r - .064f, y - .64f, y - .018f, .081f);
        m.st = grey;
        flatWall(m, x + .055f, r - .055f, y - .67f, y - .64f, .094f);
      }
      m.st = white;
      flatWall(m, x + .055f, r - .055f, y + .08f, top - .21f, .073f);
      if (door) {
        m.st = silver;
        flatWall(m, c - .031f, c + .031f, .09f, y, .103f);
        if (fine) for (float a : {c - .12f, c + .12f}) m.box({a, 1.13f, .16f}, {.022f, .23f, .046f});
        shopName(m, "HANFORD'S", 2, c, y + .96f, .096f, r - x - .29f, .34f, 0x201e21);
        shopName(m, "TIRE & SERVICE", 0, c, y + .52f, .096f, r - x - .34f, .16f, 0x201e21, .04f, false);
      } else if (fine) {
        // A tyre and its rim in the white panel over the window.
        disc(m, c, y + .78f, .58f, .094f, black);
        disc(m, c, y + .78f, .36f, .106f, silver);
        disc(m, c, y + .78f, .309f, .117f, black);
        m.st = silver;
        const vec3 centre{c, y + .78f, .128f};
        for (int spoke = 0; spoke < 5; ++spoke) {
          const float a = TAU * spoke / 5;
          strip(m, centre, centre + vec3{.328f * sinf(a), .328f * cosf(a), 0}, {0, 0, 1}, .082f);
        }
        disc(m, c, y + .78f, .098f, .14f, grey);
        disc(m, c, y + .78f, .058f, .155f, silver);
      }
    }
  }
  // Fred Landon branch. The two lines of metal letters are on the stone
  // to the right of the glass, above the ramp along the building.
  void landonLibrary(MB &m, float w, float H, bool fine) {
    const Finish stone = S(0xaa815b, M_BRICK, .94f, 0, 1), sill = S(0xaca79b, M_STONE, .87f, 0, .5f),
                 white = S(0xe2dfd7, M_METAL, .4f, 0, .35f), rail = S(0x84898a, M_METAL, .42f, 0, .49f);
    m.st = stone;
    m.quadUV({0, -.75f, 0}, {w, -.75f, 0}, {w, H, 0}, {0, H, 0}, {0, -1.14f, w, H * 1.52f});
    m.st = sill;
    for (float x : {.18f, w - .18f}) m.box({x, H * .5f, .06f}, {.18f, H * .5f, .15f});
    m.st = white;
    m.bbox({-.52f, H - .71f, -.66f}, {w + .52f, H + .22f, .54f}, 0);
    const float l = w * .172f, r = w * .596f, centre = (l + r) * .5f, d = (l + centre) * .5f;
    flatWall(m, l, r, .56f, H - .7f, .06f);
    for (int j = 0; j < 4; j++) {
      const float x0 = lerp(l, r, j * .25f) + .045f, x1 = lerp(l, r, (j + 1) * .25f) - .045f;
      libraryPane(m, x0, x1, 2.94f, 3.61f, .076f, d, .64f);
      libraryPane(m, x0, x1, .73f, j < 2 ? 2.8f : 2.87f, .076f, d, .64f);
      m.st = S(0xc0b798, M_PLAIN, .53f);
      flatWall(m, x0, x1, 3.69f, H - .75f, .076f);
      m.st = white;
      m.box({(x0 + x1) * .5f, 1.44f, .11f}, {(x1 - x0) * .5f, .045f, .026f});
      if (j < 2) m.box({j ? x0 + .09f : x1 - .09f, 1.65f, .14f}, {.023f, .22f, .044f});
    }
    const float x = (w + r) * .5f;
    shopName(m, "PUBLIC LIBRARY", 8, x - .83f, 3.42f, .044f, 2.97f, .27f, 0x403c38, .01f, false);
    shopName(m, "THE FRED LANDON BRANCH", 8, x, 2.92f, .044f, 4.66f, .26f, 0x403c38, .01f, false);
    m.st = white;
    m.box({l * .54f, 3.46f, .083f}, {.92f, .39f, .07f});
    shopName(m, "London Public Library", 8, l * .54f, 3.48f, .169f, 1.65f, .21f, 0x246d88);
    m.st = rail;
    m.box({r + .89f, 1.92f, .03f}, {.31f, .21f, .025f});
    for (float light : {d, x}) m.box({light, H - .59f, .58f}, {.24f, .09f, .14f});
    const float edge = centre + .5f;
    const auto step = [&](float a, float b, float z0, float z1, float y) {
      m.st = sill;
      m.bbox({a, -.32f, z0}, {b, y, z1}, 4);
      if (fine) lumpSolid(m.X, {a, -.32f, z0}, {b, y, z1}, SF_CONCRETE);
    };
    m.st = S(0xb8b2a7, M_SIDEWALK, .9f);
    m.quad({.41f, .045f, 2.2f}, {.41f, .045f, 5.28f}, {edge, .045f, 5.28f}, {edge, .045f, 2.2f});
    step(.4f, edge, 0, 1.48f, .64f);
    for (int i = 0; i < 3; ++i) step(.4f, edge, 1.48f + i * .34f, 1.82f + i * .34f, .48f - .16f * i);
    if (fine) for (float a : {.47f, l, edge - .06f})
      handrail(m.X, {a, .64f, 1.37f}, {a, 0, 2.65f}, .91f, rail);
    const float end = w - .34f;
    m.st = sill;
    m.quad({edge, .64f, 1.48f}, {end, .018f, 1.48f}, {end, .018f, .12f}, {edge, .64f, .12f});
    m.quad({edge, -.32f, 1.48f}, {end, -.32f, 1.48f}, {end, .018f, 1.48f}, {edge, .64f, 1.48f});
    if (fine) {
      handrail(m.X, {edge, .64f, 1.45f}, {end, 0, 1.45f}, .96f, rail);
      m.st = rail;
      for (int j = 1; j < 48; j++) {
        const vec3 foot{lerp(edge, end, j / 48.f), .64f * (1 - j / 48.f), 1.45f};
        m.cyl(foot, foot + vec3{0, .96f, 0}, .014f, .014f, 5, false);
      }
      for (int j = 0; j < 16; ++j)
        lumpSolid(m.X, {lerp(edge, end, j / 16.f), -.32f, 0}, {lerp(edge, end, (j + 1) / 16.f), .64f - j * .04f, 1.45f}, SF_CONCRETE);
    }
  }
  // First Congregational Church tower on Dundas. The four roof courses
  // follow the setbacks of the solid under the slate.
  static void congregationalTower(MB &m, const TownLook &k, float w, float H, float base, bool fine) {
    const float x = w * .5f;
    const Finish dark = S(0x302d2e, M_METAL, .58f), brick = S(0xc6b58f, M_BRICK, .89f, 0, .5f),
                 red = S(0x903e27, M_BRICK, .91f), pale = S(0xd9c7a4, M_STONE, .85f),
                 amber = S(0x483627, M_PLAIN, .31f), honey = S(0x996037, M_PLAIN, .29f);
    if (k.is("remnant", "slate")) {
      const auto at = [&](float u, float y, float d = 0.f) {
        return vec3{u, y, .3f * (1 - y / H) + d};
      };
      m.st = S(0x555458, M_ROOF, .78f);
      m.quad(at(-.31f, 0), at(w + .31f, 0), at(w + .01f, H), at(-.01f, H));
      m.st = dark;
      m.quad(at(-.32f, 0, .02f), at(-.25f, 0, .02f), at(.05f, H, .02f), at(-.02f, H, .02f));
      if (fine) {
        for (int i = 0; i < 6; ++i) {
          const float y = H * i / 6, d = .3f * (1 - y / H);
          m.quad(at(-d, y, .009f), at(w + d, y, .009f), at(w + d, y + .016f, .009f), at(-d, y + .016f, .009f));
        }
        const int n = (int)roundf(w / .26f);
        const float y = .53f * H;
        m.st = S(0x726f66, M_PLAIN, .79f);
        for (int i = 0; i < n; ++i) {
          const float u = (i + .5f) * w / n;
          m.quad(at(u, y - .19f, .015f), at(u + .117f, y, .015f), at(u, y + .19f, .015f), at(u - .117f, y, .015f));
        }
      }
      if (base > 22 && base < 24) {
        m.st = dark;
        m.quad(at(x - .26f, .02f, .042f), at(x + .26f, .02f, .042f), at(x + .26f, .91f, .042f), at(x - .26f, .91f, .042f));
        m.quad(at(x - .31f, .91f, .042f), at(x + .31f, .91f, .042f), at(x, H, .042f), at(x, H, .042f));
        m.st = honey;
        m.quad(at(x - .159f, .12f, .061f), at(x + .159f, .12f, .061f), at(x + .159f, .85f, .061f), at(x - .159f, .85f, .061f));
      }
      return;
    }
    if (k.is("remnant", "eave")) {
      m.st = dark;
      flatWall(m, 0, w, 0, H);
      m.bbox({-.07f, H - .10f, 0}, {w + .07f, H, .07f}, 16);
      m.bbox({-.025f, 0, 0}, {w + .025f, .08f, .025f}, 16);
      return;
    }
    m.st = brick;
    flatWall(m, 0, w, base > 0 ? 0 : -.65f, H);
    // Alternating red and cream voussoirs with a dark hood mould.
    const auto rim = [&](float u, float y, float r, float thick, bool round) {
      const int n = round ? 24 : 16;
      for (int i = 0; i < n; ++i) {
        const auto point = [&](int j, float radius) {
          const float a = (round ? TAU : PI) * j / n;
          return vec3{u + radius * cosf(a), y + radius * sinf(a), .068f};
        };
        m.st = i % 2 ? red : pale;
        m.quad(point(i, r), point(i, r + thick), point(i + 1, r + thick), point(i + 1, r));
      }
    };
    const auto eye = [&](float u, float y, float r) {
      disc(m, u, y, r, .035f, dark);
      disc(m, u, y, r * .86f, .053f, amber);
      if (fine && r > .5f)
        for (int i = 0; i < 10; ++i) {
          const float a = i * TAU / 10;
          disc(m, u + .69f * r * cosf(a), y + .69f * r * sinf(a), .125f * r, .059f, dark, 6);
        }
      rim(u, y, r, r * .34f, true);
    };
    if (k.is("remnant", "eyes")) {
      for (int i = -1; i <= 1; ++i) eye(x + i * 1.03f, H * .51f, .37f);
      return;
    }
    const auto belt = [&](float y, float r) {
      m.st = dark;
      for (float a : {0.f, x + r}) m.bbox({a, y - .055f, 0}, {a + x - r, y + .055f, .12f}, 16);
    };
    const auto window = [&](float u, float y, float r, float h) {
      const float sy = y + h - r;
      arch(m, u, y, 2 * r, h, .027f, dark, false, 8);
      arch(m, u, y + .08f, 2 * r - .16f, h - .16f, .042f, amber, false, 8);
      rim(u, sy, r, .24f, false);
      m.st = pale;
      m.box({u, y, .095f}, {r + .18f, .061f, .108f});
      if (!fine) return;
      for (float t : {.31f, .79f}) {
        m.st = honey;
        flatWall(m, u - r + .08f, u + r - .08f, lerp(y, sy, t), lerp(y, sy, t) + .087f, .05f);
      }
      m.st = dark;
      disc(m, u, sy + r * .64f, r * .287f, .089f, dark, 20);
      disc(m, u, sy + r * .64f, r * .196f, .103f, amber, 20);
      m.st = dark;
      m.box({u, (y + sy) * .5f, .067f}, {.036f, (sy - y) * .5f, .022f});
      for (float a : {-1.f, 1.f}) for (int i = 0; i < 8; ++i) {
        const auto pt = [&](int j) {
          return vec3{u + (a + cosf(j * PI / 8)) * r * .48f, sy + sinf(j * PI / 8) * r * .48f, .075f};
        };
        strip(m, pt(i), pt(i + 1), {0, 0, 1}, .06f);
      }
    };
    if (base < 1) {
      for (float a : {-.58f, .58f}) window(x + a, .79f, .47f, 2.96f);
      m.st = brick;
      for (float a : {.32f, w - .32f}) m.box({a, H * .5f, .12f}, {.32f, H * .5f, .18f});
    } else {
      const bool lower = base < 10;
      const float h = lower ? 3.35f : H - .93f, r = lower ? .63f : .71f;
      const float sy = .29f + h - r;
      arch(m, x, sy, 2 * r + .69f, r + .345f, .012f, dark, false, 8);
      window(x, .29f, r, h);
      belt(sy, r + .29f);
      m.st = red;
      flatWall(m, 0, w, H - .16f, H, .018f);
      if (lower) {
        belt(4.01f, 0);
        eye(x, 5.12f, .62f);
        belt(5.12f, .79f);
      }
    }
  }
  // The former East London town hall. The projecting tower is a separate
  // footprint. Its central entrance and the two shop windows share a cornice.
  void aeolianWall(MB &m, float w, float H, bool tower, bool front, bool fine) {
    const Finish buff = S(0x79664f, M_BRICK, .84f), red = S(0x652f21, M_BRICK, .87f),
                 sand = S(0xae8453, M_BRICK, .84f), brown = S(0x46352d, M_PLAIN, .73f),
                 slate = S(0x404754, M_ROOF, .76f), trim = S(0xe2ded3, M_PLAIN, .72f),
                 sash = S(0xbec0b9, M_METAL, .58f), glass = S(0x676f75, M_PLAIN, .24f);
    const float x = w * .5f, G = 5.55f;
    const auto band = [&](float a, float b, float y, float h, float z, Finish f) {
      m.st = f;
      m.bbox({a, y, 0}, {b, y + h, z}, 16);
    };
    m.st = buff;
    flatWall(m, 0, w, 0, H);
    band(0, w, 0, G, .034f, sand);
    band(0, w, G - .22f, .25f, .23f, brown);
    band(0, w, H - .46f, .21f, .19f, brown);
    band(-.23f, w + .23f, H - .24f, .28f, .26f, tower ? red : slate);
    if (w < 2) return;
    for (float y : {9.3f, 9.74f, 11.61f, H - .78f}) band(0, w, y, .095f, .05f, red);
    if (fine)
      for (float u = .3f; u < w - .2f; u += .46f)
        band(u - .11f, u + .11f, H - .94f, .5f, .145f, buff);
    const auto light = [&](float u, float y, float r, float h, bool round) {
      if (round) {
        arch(m, u, y, 2 * r + .48f, h + r + .22f, .071f, red, false, 9);
        arch(m, u, y, 2 * r, h + r, .086f, trim, false, 9);
        if (fine) for (int i = 1; i < 16; i += 2) {
          const auto pt = [&](int j, float a) {
            return vec3{u + a * cosf(j * PI / 17), y + h + a * sinf(j * PI / 17), .098f};
          };
          m.st = sand;
          m.quad(pt(i, r), pt(i, r + .22f), pt(i + 1, r + .22f), pt(i + 1, r));
        }
      } else band(u - r - .08f, u + r + .08f, y + h, .21f, .076f, red);
      band(u - r, u + r, y, h, .10f, sash);
      m.st = glass;
      flatWall(m, u - r + .078f, u + r - .078f, y + .08f, y + h - .08f, .119f);
      if (!fine) return;
      band(u - r - .12f, u + r + .12f, y - .07f, .1f, .21f, brown);
      for (float t : {.48f, .85f}) band(u - r, u + r, y + h * t, .064f, .144f, sash);
      if (r > .6f) band(u - .023f, u + .023f, y, h, .15f, trim);
    };
    if (tower) {
      for (float u : {0.f, w - .53f}) band(u, u + .53f, 0, H - .44f, .18f, buff);
      for (float y : {14.9f, 15.36f, 17.84f, 18.02f}) band(0, w, y, .12f, .204f, red);
      arch(m, x, 15.41f, 3.96f, 1.98f, .084f, red, false, 10);
      arch(m, x, 15.41f, 3.41f, 1.71f, .105f, front ? trim : buff, false, 10);
      if (!front) return;
      if (fine) {
        // Pale bricks in the arch, and narrow boards inside the half circle.
        for (int i = 1; i < 20; i += 2) {
          const auto point = [&](int j, float r) {
            return vec3{x + r * cosf(j * PI / 20), 15.41f + r * sinf(j * PI / 20), .115f};
          };
          m.st = sand;
          m.quad(point(i, 1.71f), point(i, 1.956f), point(i + 1, 1.956f), point(i + 1, 1.71f));
        }
        for (int i = -5; i <= 5; ++i) {
          const float a = i * .295f;
          band(x + a - .015f, x + a + .015f, 15.42f, sqrtf(2.79f - a * a), .118f, sash);
        }
        band(x - 1.79f, x + 1.79f, 15.36f, .11f, .24f, brown);
      }
      for (int j = -1; j <= 1; ++j) light(x + j * 1.29f, 12.23f, .45f, 2.92f, false);
      for (float a : {-1.f, 1.f}) light(x + a * .93f, 5.75f, .61f, 3.71f, false);
      band(x - 1.83f, x + 1.83f, 10.63f, 1.28f, .14f, brown);
      band(x - 1.69f, x + 1.69f, 10.76f, 1.02f, .17f, S(0xa58d70, M_STONE, .82f));
      for (float u : {0.f, w - .79f}) {
        band(u, u + .79f, 0, G - .22f, .24f, sand);
        band(u - .04f, u + .83f, 2.96f, .16f, .29f, trim);
      }
      arch(m, x, 0, 3.22f, 4.59f, .107f, brown, false, 12);
      arch(m, x, 0, 2.87f, 4.4f, .129f, S(0x332921, M_PLAIN, .82f), false, 12);
      arch(m, x, 2.76f, 1.99f, 1.07f, .147f, glass, false, 10);
      if (fine) {
        band(x - 1, x + 1, 2.76f, .071f, .179f, brown);
        for (int i = -2; i <= 2; ++i)
          band(x + .35f * i - .033f, x + .35f * i + .033f, 2.81f, sqrtf(1 - .1225f * i * i), .171f, brown);
        shopName(m, "795", 10, .395f, 2.54f, .257f, .51f, .24f, 0x281f19, 0, false);
      }
      band(x - 1.07f, x + 1.07f, 0, 2.73f, .152f, S(0x251f20, M_PLAIN, .76f));
      for (float a : {-1.f, 1.f}) {
        const float u = x + a * .48f;
        m.st = glass;
        flatWall(m, u - .41f, u + .41f, .36f, 2.55f, .167f);
        band(x + a * .12f - .023f, x + a * .12f + .023f, 1, .51f, .193f, trim);
      }
      shopName(m, "AEOLIAN HALL", 10, x, 4.943f, .135f, 3.96f, .381f, 0x31221c, .01f, false);
      return;
    }
    if (front && w > 12) {
      for (float u : {2.42f, w - 1.88f}) {
        light(u, 5.77f, .73f, 4, true);
        for (float a : {-1.f, 1.f}) light(u + 1.37f * a, 5.77f, .327f, 3.65f, false);
        const float r = u < x ? 1.94f : 1.58f;
        band(u - r, u + r, .54f, 3.89f, .116f, S(0x363332, M_PLAIN, .37f));
        band(u - r, u + r, 3.5f, .90f, .136f, S(0x554f47, M_PLAIN, .78f));
        if (fine) {
          if (u < x) shopName(m, "SCHOOL OF MUSIC", 10, u, 3.89f, .157f, 3.12f, .225f, 0xd4ac68, .01f, false);
          else {
            shopName(m, "PERFORMING", 10, u, 4.03f, .157f, 2.62f, .225f, 0xd4ac68, .01f, false);
            shopName(m, "ARTS CENTRE", 10, u, 3.77f, .157f, 2.62f, .225f, 0xd4ac68, .01f, false);
          }
        }
        m.st = brown;
        bow(m, u, 4.4f, r * 2, .41f, .086f, .148f, 16);
        if (u < x) {
          for (int i = 0; i <= 5; ++i)
            band(u - r + .4f * i * r - .024f, u - r + .4f * i * r + .024f, .5f, 2.99f, .186f, sash);
          for (float y : {.51f, 1.11f, 1.7f, 2.29f, 2.88f, 3.46f}) band(u - r, u + r, y, .042f, .19f, sash);
        } else {
          for (float a : {-1.f, 1.f}) {
            const float c = u + a * (r + .52f) * .5f;
            band(c - .51f, c + .51f, .49f, 2.94f, .175f, S(0x90826b, M_PLAIN, .84f));
            if (fine) for (int j = -4; j <= 4; ++j)
              band(c + .11f * j, c + .11f * j + .035f, .5f, 2.91f, .188f, S(0x766956, M_PLAIN, .86f));
          }
          band(u - .51f, u + .51f, 0, 3.41f, .17f, brown);
          band(u - .43f, u + .43f, .29f, 2.85f, .197f, S(0x251f20, M_PLAIN, .76f));
          band(u + .32f, u + .36f, 1.27f, .41f, .23f, sash);
        }
        // The dormer cheeks run back into the slope.
        m.st = trim;
        m.bbox({u - .84f, H, -2.52f}, {u + .84f, H + 1.95f, -.28f});
        ridge(m.X * mTrans({u, H, -.28f}) * mYaw(PI * .5f), -2.29f, 0, 0, .84f, 1.95f, 1.14f, slate, trim, .1f);
        m.st = glass;
        flatWall(m, u - .64f, u + .64f, H + .13f, H + 1.86f, -.245f);
        m.st = trim;
        flatWall(m, u - .64f, u + .64f, H + 1, H + 1.06f, -.232f);
        flatWall(m, u - .018f, u + .018f, H + .12f, H + 1.86f, -.228f);
        // The slate reaches the dormer face at about H + .58.
        m.bbox({u - .89f, H + .53f, -.35f}, {u + .89f, H + .64f, -.19f});
        if (fine) for (float a : {-1.f, 1.f}) {
          const vec3 p{u + .89f * a, H + 1.94f, -.17f}, q{u, H + 3.13f, -.17f};
          m.cyl(p, q, .056f, .056f, 5);
        }
      }
      // Hipped slate roof with a flat crown. The rear wall is a little
      // narrower than the Dundas elevation and offset towards Rectory.
      vec3 foot[] = {{-.17f,H,.17f},{w+.17f,H,.17f},{w-1.9f,H,-34.4f},{-1.58f,H,-33.5f}};
      vec3 peak[] = {{2.4f,H+3.6f,-2.6f},{w-2.4f,H+3.6f,-2.6f},{w-4.4f,H+3.6f,-31.5f},{1.1f,H+3.6f,-30.9f}};
      m.st = slate;
      for (int i = 0; i < 4; ++i) {
        int j = (i + 1) % 4;
        m.quad(foot[i], foot[j], peak[j], peak[i]);
      }
      m.quad(peak[0], peak[1], peak[2], peak[3]);
      m.st = buff;
      m.bbox({w - 2.16f, H, -5.21f}, {w - 1.4f, H + 4.15f, -4.12f});
      m.st = brown;
      m.bbox({w - 2.24f, H + 4.15f, -5.29f}, {w - 1.32f, H + 4.32f, -4.04f});
    } else if (w > 3) {
      const int n = std::max(1, (int)roundf(w / 4.41f));
      for (int i = 0; i < n; ++i) {
        const float u = (i + .5f) * w / n;
        light(u, 5.77f, .85f, 4, true);
        if (w > 14) light(u, 1.12f, .78f, 2.56f, true);
        band(u - .5f * w / n, u - .5f * w / n + .36f, G, H - G - .45f, .163f, buff);
      }
    }
  }
  // City Hall on Dufferin. Two glazed storeys carry the curved office wall.
  static void cityHallWall(MB &m, const TownLook &k, float w, float H, int seed, bool fine) {
    const Finish buff = S(0xb5a892, M_STONE, .82f, 0, .6f), dark = S(0x353232, M_STONE, .74f),
                 silver = S(0xb9bfc2, M_METAL, .54f, 0, .25f), frame = S(0x232322, M_METAL, .52f, 0, .24f);
    const auto band = [&](float a, float b, float y0, float y1, float z, Finish f) {
      m.st = f;
      m.bbox({a, y0, 0}, {b, y1, z}, 16);
    };
    if (k.is("cityhall", "plant")) {
      m.st = silver;
      flatWall(m, 0, w, 0, H);
      if (fine) for (float a = .25f; a < w; a += .36f)
        band(a - .024f, a + .024f, 0, H, .048f, silver);
      const int n = std::max(1, (int)roundf(w / 5));
      for (int i = 0; i < n; ++i) band(w * i / n, w * i / n + .23f, 0, H + .13f, .21f, silver);
      band(0, w, H - .12f, H, .13f, silver);
      return;
    }
    if (k.is("cityhall", "entry")) {
      m.st = dark;
      flatWall(m, 0, w, 0, H);
      band(0, w, H - .17f, H, .11f, silver);
      if (w > 8 && w < 9) {  // the short face looks onto Dufferin
        glassWall(m, .36f, w - .36f, .08f, H - .74f, .06f, 1, 0, H / 3, seed);
        band(.31f, w - .31f, 3.86f, 5.3f, .24f, silver);
        band(.31f, w - .31f, 7.41f, 8.42f, .16f, silver);
        band(.31f, w - .31f, H - .98f, H - .17f, .16f, silver);
        if (fine) {
          for (float u : {.76f, w * .5f - 1.66f, w * .5f, w * .5f + 1.66f, w - .76f})
            band(u - .058f, u + .058f, 0, 3.85f, .21f, frame);
          band(.7f, w - .7f, 2.78f, 2.91f, .21f, frame);
          for (float a : {-1.f, 1.f}) band(w * .5f + a * .2f - .03f, w * .5f + a * .2f + .03f, .84f, 1.64f, .28f, silver);
        }
      } else if (w > 9 && w < 10) {
        glassWall(m, 1.43f, w, .05f, 3.24f, .082f, 0, 0, 3.3f, seed);
        band(1.38f, w, 3.24f, 3.52f, .28f, frame);
        shopName(m, "CITY HALL", 9, w * .65f, 5.31f, .08f, 4.65f, .44f, 0xeae6e1, .02f, false);
      }
      return;
    }
    const float G = 9.2f, f = (H - G - 1.64f) / 9;
    glassWall(m, 0, w, 0, G, 0, 0, 0, G * .5f, seed);
    band(0, w, G * .5f - .56f, G * .5f + .46f, .35f, buff);
    const int n = std::max(1, (int)roundf(w / 7.3f));
    for (int i = 0; i <= n; ++i) {
      const float a = i * w / n;
      band(std::max(0.f, a - .34f), std::min(w, a + .34f), 0, G + .45f, .46f, buff);
    }
    // A slim shadow line runs from one window head to the next.
    glassWall(m, 0, w, G, H, 0, 2, G, f, seed);
    const int bays = std::max(1, (int)roundf(w / 2.57f));
    for (int i = 0; i <= bays; ++i) {
      const float a = i * w / bays;
      band(std::max(0.f, a - .68f), std::min(w, a + .68f), G, H, .24f, buff);
    }
    for (int j = 0; j < 9; ++j) {
      const float y = G + f * j;
      for (int i = 0; i < bays; ++i) {
        const float a = i * w / bays, b = (i + 1) * w / bays;
        band(a, b, y, y + f * .38f, .28f, buff);
      }
      band(0, w, y + f - .13f, y + f, .31f, frame);
    }
    band(0, w, H - 1.64f, H, .29f, buff);
    band(0, w, H - .18f, H + .05f, .37f, frame);
  }
  // First Baptist, seen across the parking lot on Clarence Street.
  void baptistWall(MB &m, const TownLook &k, float w, float H, bool fine) {
    const Finish brick = townMat(k, 0x94513a, "brick"), stone = S(0xb5a890, M_STONE, .78f, 0, .48f),
                 frame = S(0xd2cec1, M_METAL, .48f), glass = S(0x39383a, M_PLAIN, .24f);
    const auto slab = [&](float x, float width, float y, float height, float z, Finish f, bool solid = false) {
      const vec3 a{x - width * .5f, y, 0}, b{x + width * .5f, y + height, z};
      m.st = f;
      m.bbox(a, b, 16);
      if (solid && fine) hold(m, a, b, SF_BRICK, false);
    };
    const auto pane = [&](float x, float width, float y, float height, float z) {
      slab(x, width, y, height, z, frame);
      slab(x, width - .1f, y + .06f, height - .13f, z + .016f, glass);
      if (fine) slab(x, width, y + height * .45f, .044f, z + .023f, frame);
    };
    m.st = brick;
    flatWall(m, 0, w, 0, H);
    if (k.is("baptist", "tower")) {
      slab(w * .5f, w, H - .16f, .24f, .1f, S(0x35443e, M_METAL, .5f));
      if (w > 3) {
        slab(w * .5f, 2.16f, 1.16f, 1.98f, .09f, stone);
        slab(w * .5f, 1.84f, 1.34f, 1.62f, .12f, glass);
        if (fine) {
          for (int i = 0; i < 9; ++i) slab(w * .5f, 1.82f, 1.36f + .18f * i, .06f, .17f, S(0x52635b, M_METAL, .49f));
          slab(w * .5f, .08f, 1.28f, 1.73f, .19f, frame);
        }
      }
      return;
    }
    if (k.is("baptist", "nave")) return;
    const float c = w * .5f;
    slab(c, w, H - .14f, .16f, .06f, stone);
    if (w > 11 && w < 12) {
      // The brick face rises above the flat roof. Two concrete posts carry a changeable sign.
      const float x = w - 2.19f;
      slab(c, w, -.23f, H + 2.84f, .18f, brick);
      m.st = brick;
      m.bbox({0, H, -2.1f}, {w, H + 2.61f, 0}, 0);
      slab(c, w, H + 2.61f, .18f, .24f, frame);
      pane(x, .99f, 7.17f, 2.35f, .24f);
      slab(x, 4.06f, 5.43f, 1.49f, .3f, S(0xf0ece0, M_PLAIN, .78f));
      shopName(m, "First Baptist", 10, x, 6.35f, .33f, 3.58f, .63f, 0x23304c, 0, false);
      shopName(m, "CHURCH ON THE PARK", 9, x + .34f, 5.75f, .33f, 2.78f, .19f, 0x23304c, 0, false);
      // Carry the pavement between the posts all the way to the door.
      m.st = S(0xb6ada1, M_SIDEWALK, .86f);
      m.bbox({x - 1.95f, -.28f, .18f}, {x + 1.95f, .036f, 4.82f}, 4);
      slab(x, 2.02f, 0, 3.18f, .24f, frame);
      slab(x, 1.86f, 2.49f, .61f, .29f, glass);
      for (float s : {-1.f, 1.f}) {
        slab(x + s * .47f, .88f, .09f, 2.31f, .28f, glass);
        slab(x + s * .47f, .88f, 1.06f, .062f, .32f, frame);
        slab(x + s * .1f, .034f, .98f, .36f, .38f, frame);
        const float u = x + s * 1.61f;
        m.st = stone;
        const vec3 a{u - .19f, -.32f, 1.5f}, b{u + .19f, 3.55f, 1.93f};
        m.bbox(a, b);
        if (fine) hold(m, a, b, SF_BRICK, false);
      }
      slab(x, 4.13f, 3.54f, .97f, 2.09f, S(0x676059, M_METAL, .6f), true);
      slab(x, 3.96f, 3.63f, .8f, 2.12f, frame);
      if (fine) for (int i = 0; i < 6; ++i) slab(x, 3.93f, 3.71f + .12f * i, .012f, 2.14f, stone);
      return;
    }
    slab(c, w, -.28f, 1.22f, .07f, stone);
    if (w > 15) {
      for (float x : {w * .16f, w * .42f, w * .68f}) {
        slab(x, 2.95f, 3.06f, 4.8f, .12f, stone);
        for (float s : {-1.f, 1.f}) {
          const float u = x + s * .66f;
          pane(u, 1.08f, 3.29f, 4.32f, .16f);
          slab(u, 1.21f, s > 0 ? 6.12f : 4.38f, .48f, .22f, stone);
          pane(u, .93f, .12f, .74f, .1f);
        }
      }
      pane(w * .91f, .81f, 3.19f, 3.94f, .1f);
    } else if (w > 5 && w < 8) {
      for (int i = 0; i < 3; ++i) {
        const float u = w - .86f - i * 1.58f;
        pane(u, 1.13f, 3.21f, 2.43f, .1f);
        pane(u, 1.16f, .15f, .66f, .1f);
      }
    } else if (w > 8) {
      pane(c, .83f, 2.51f, 1.56f, .12f);
      pane(c, .83f, .18f, .66f, .12f);
    }
  }
  // The rounded metal roofs above Museum London's galleries and Ridout entrance.
  // Each barrel encloses four successively narrower roof blocks in the pack.
  static void galleryRoof(MB &m, float w, bool porch, bool fine) {
    const float depth = porch ? 4.08f : 3.84f, radius = depth + .72f, rise = porch ? 3.64f : 4.58f;
    const Finish metal = S(0xa6aaad, M_METAL, .45f), seam = S(0x70777b, M_METAL, .5f);
    const auto point = [&](float x, float t, float lift) {
      return vec3{x, (rise + lift) * sinf(t), (radius + lift) * cosf(t) - depth};
    };
    const int n = fine ? 20 : 12;
    for (int i = 0; i < n; ++i) {
      const float a = PI * i / n, b = PI * (i + 1) / n;
      m.st = metal;
      m.quad(point(-.18f, a, 0), point(w + .18f, a, 0), point(w + .18f, b, 0), point(-.18f, b, 0));
      for (float x : {-.18f, w + .18f}) {
        const vec3 c{x, 0, -depth};
        m.quad(c, point(x, x < 0 ? a : b, 0), point(x, x < 0 ? b : a, 0), c);
      }
      m.st = seam;
      const int count = fine ? std::max(2, (int)roundf(w / .63f)) : 2;
      for (int j = 0; j <= count; ++j) {
        const float x = j * w / count, d = !j || j == count || j * 2 == count ? .16f : .015f;
        m.quad(point(x - d, a, .021f), point(x + d, a, .021f), point(x + d, b, .021f), point(x - d, b, .021f));
      }
    }
    m.st = metal;
    m.bbox({-.18f, -.12f, -.01f}, {w + .18f, .06f, .72f}, 16);
  }
  static void museumWall(MB &m, float w, float H, bool porch, int seed, bool fine) {
    const Finish stone = S(0xaaa599, M_STONE, .8f, 0, .55f), grey = S(0x696a70, M_METAL, .59f),
                 silver = S(0xb9bcbc, M_METAL, .4f), joint = S(0x37383e, M_PLAIN, .62f);
    const auto panel = [&](float x, float end, float y, float top, float z, Finish f) {
      m.st = f;
      m.bbox({x, y, 0}, {end, top, z}, 16);
    };
    if (porch) {
      m.st = stone;
      flatWall(m, 0, w, -.24f, H);
      glassWall(m, w * .18f, w - .58f, .12f, 2.95f, .055f, 6, 0, 3.5f, seed);
      panel(0, w, 2.94f, H, .26f, stone);
      panel(0, w, H - .11f, H, .32f, silver);
      for (float x : {w * .18f, w * .48f, w - .56f}) panel(x - .22f, x + .22f, -.18f, 2.95f, .24f, stone);
      if (!fine) return;
      const float c = .32f * w;
      panel(c - 2, c + 2, 0, 2.94f, .09f, joint);
      for (int i = -2; i < 2; ++i) {
        const float x = c + i;
        glassWall(m, x + .048f, x + .95f, .22f, 2.52f, .114f, 6, 0, 3, seed + i);
        panel(x - .035f, x + .035f, 0, 2.7f, .14f, silver);
        panel(x, x + 1, 1.02f, 1.1f, .17f, silver);
      }
      panel(c - 2, c + 2, 2.55f, 2.72f, .15f, silver);
      return;
    }
    m.st = grey;
    flatWall(m, 0, w, -.24f, H);
    for (int i = 1; i < 14; ++i) {
      const float x = w * i / 14;
      panel(x, x + .028f, 0, H, .024f, joint);
    }
    for (float y : {.22f, 2.77f, 5.39f}) panel(0, w, y, y + .48f, .06f, silver);
    panel(0, w, H - .12f, H, .084f, silver);
    // Keep the whole sign on the exposed wall beyond the porch roof.
    const float x = w * .852f;
    panel(x - 3.77f, x + 3.77f, 3.25f, 5.39f, .14f, S(0x124691, M_PLAIN, .53f, .19f));
    shopName(m, "Museum", 0, x, 4.82f, .17f, 5.68f, .83f, 0xffffff, .73f, false);
    shopName(m, "London", 0, x, 3.86f, .17f, 5.68f, .83f, 0xffffff, .73f, false);
  }
  template<class Point>
  static void mapleOnCloth(MB &m, float face, Point point) {
    for (float side : {-1.f, 1.f}) {
      const auto fan = [&](vec2 middle, const std::vector<vec2> &outline) {
        const vec3 c = point(side * middle.x, middle.y);
        for (size_t i = 1; i < outline.size(); ++i) {
          const vec3 a = point(side * outline[i - 1].x, outline[i - 1].y), b = point(side * outline[i].x, outline[i].y);
          if (side * face > 0) m.quad(c, b, a, a);
          else m.quad(c, a, b, b);
        }
      };
      fan({0, -.14f}, {{0, .77f}, {.15f, .49f}, {.32f, .57f}, {.25f, .12f}, {.45f, .31f},
                       {.45f, -.34f}, {.39f, -.39f}, {.44f, -.53f}, {0, -.47f}});
      fan({.45f, -.12f}, {{.45f, .31f}, {.52f, .18f}, {.77f, .23f}, {.70f, 0}, {.80f, -.05f}, {.45f, -.34f}});
    }
    const float dx = face > 0 ? .039f : -.039f;
    m.quad(point(-dx, -.77f), point(dx, -.77f), point(dx, -.46f), point(-dx, -.46f));
  }
  // London City Centre at Wellington and Dundas. Continuous ribbons
  // of glass turn the corners behind pairs of tall concrete fins.
  static void centreWall(MB &m, float w, float H, int floors, int seed) {
    const Finish concrete = S(0xa89e8b, M_STONE, .87f, 0, .08f);
    const Finish dark = S(0x343735, M_METAL, .66f);
    const int rows = std::max(1, floors - 3);
    const float low = 14.7f, high = H - 3.65f, pitch = (high - low) / rows;
    glassWall(m, 0, w, 0, low, 0, 3, 0, 4.83f, seed);
    glassWall(m, 0, w, low, H, 0, 3, low, pitch, seed);
    m.st = concrete;
    for (int i = 0; i <= rows; ++i) {
      const float y = low + pitch * i;
      m.bbox({-.16f, y - .20f * pitch, -.05f}, {w + .16f, y + .20f * pitch, .16f}, 16);
    }
    m.bbox({-.17f, 3.88f, -.04f}, {w + .17f, 5.91f, .17f}, 16);
    m.bbox({-.17f, 9.08f, -.04f}, {w + .17f, 11.36f, .17f}, 16);
    m.st = dark;
    m.bbox({-.13f, 11.36f, -.04f}, {w + .13f, low - .2f * pitch, .13f}, 16);
    m.bbox({0, high + .19f * pitch, -.04f}, {w, H, .14f}, 16);
    m.st = concrete;
    m.bbox({-.23f, H - 2.46f, -.08f}, {w + .23f, H + .24f, .23f}, 16);
    if (w > 16) {
      const float inset = w > 33 ? w * .165f : w * .063f;
      m.bbox({inset, H - 2.72f, .02f}, {w - inset, H + 3.49f, 1.25f}, 0);
      for (float x : {inset, w - inset})
        m.box({x, (H + 4.56f) * .5f, .74f}, {.77f, (H + 4.56f) * .5f, .92f});
      m.st = dark;
      m.box({w * .5f, H - 2.81f, .62f}, {w * .5f - inset, .12f, .62f});
      m.box({w * .5f, H + .13f, 1.26f}, {w * .5f - inset, .067f, .032f});
    }
  }
  // The two rows of blue steel towers above the six gates of Fanshawe Dam.
  // Keep the corners inside the footprint of each supporting column.
  static void hoistWall(MB &m, float w, float H, bool fine) {
    m.st = S(0x35586c, M_METAL, .56f);
    if (H > 9) {
      m.box({.083f, H * .5f, -.083f}, {.083f, H * .5f, .083f});
      m.box({w * .5f, .29f, -.036f}, {w * .5f, .29f, .036f});
      m.box({w * .5f, H - .25f, -.036f}, {w * .5f, .25f, .036f});
      const int n = w > 1 ? 6 : 4;
      for (int j = 0; j < n; ++j) {
        const float y = .54f + (H - 1) * j / n, h = (H - 1) / n;
        m.box({w * .5f, y, -.04f}, {w * .5f, .058f, .042f});
        if (w > 1 || fine) {
          strut(m, {.1f, y, -.04f}, {w - .1f, y + h, -.04f}, .072f, .093f);
          strut(m, {w - .1f, y, -.04f}, {.1f, y + h, -.04f}, .072f, .093f);
        }
      }
      return;
    }
    flatWall(m, 0, w, 0, H);
    if (w < 50 || H < 1) return;
    // Guard rail above the long girder.
    m.box({w * .5f, H + .97f, -.12f}, {w * .5f, .046f, .048f});
    m.box({w * .5f, H + .5f, -.12f}, {w * .5f, .031f, .032f});
    for (int i = 0; i <= 36; ++i)
      m.box({.12f + (w - .24f) * i / 36, H + .48f, -.12f}, {.042f, .5f, .043f});
  }
  // Stoney Creek. Glass wraps both sides of each fold above the brick.
  // Meet the adjacent plane at the same setback even at the short returns.
  static void stoneyWindows(MB &m, const TownHouse &h, int e, float w, float H, bool fine) {
    const int n = (int)h.p.size();
    const vec2 a = h.p[(e + 1) % n], b = h.p[e], r = (b - a) * (1.f / w);
    const float z = .39f, sill = 2.96f;
    const auto corner = [&](vec2 side) {
      side = side * (1.f / std::max(.01f, len(side)));
      return z * (r.y * side.x - r.x * side.y) / std::max(.3f, 1 + dot(side, r));
    };
    const vec2 prev = a - h.p[(e + 2) % n], next = h.p[(e + n - 1) % n] - b;
    const bool start = len(prev) > 4.3f, end = len(next) > 4.3f;
    const float l = start ? 0 : corner(prev), u = end ? w : w + corner(next);
    const Finish frame = S(0x232326, M_METAL, .57f);
    m.st = S(0x685f62, M_BRICK, .92f, 0, .5f);
    flatWall(m, 0, w, -.4f, sill);
    // Three low windows beneath the first folds. Count along the
    // sawtooth from the north end, skipping the short returns.
    if (w > 3) {
      int bay = 0;
      for (int i = 1; i < n; ++i) {
        const float span = len(h.p[(e + i + 1) % n] - h.p[(e + i) % n]);
        if (span > 4.3f) break;
        if (span > 3) ++bay;
      }
      if (bay < 3) {
        glassWall(m, .12f, w - .12f, .22f, sill, .032f, 3, .22f, sill - .22f, h.seed % 60 + e);
        m.st = frame;
        for (float x : {.12f, w * .5f, w - .12f})
          m.box({x, (sill + .22f) * .5f, .05f}, {.037f, (sill - .22f) * .5f, .04f});
        m.box({w * .5f, .22f, .073f}, {w * .5f - .07f, .041f, .08f});
      }
    }
    glassWall(m, l, u, sill, H, z, 0, sill, H - sill, h.seed % 60 + e);
    m.st = frame;
    for (float y : {sill, H - .043f})
      m.box({(u + l) * .5f, y, z * .5f}, {(u - l) * .5f, .069f, z * .5f + .027f});
    for (float x : {l, u}) {
      const float back = ((x == l && start) || (x == u && end)) ? z * .5f : 0;
      m.box({x, (sill + H) * .5f, z - back}, {.057f, (H - sill) * .5f, .057f + back});
    }
    if (!fine) return;
    for (float y : {sill + 1.36f, H - 1.22f})
      flatWall(m, l, u, y, y + .045f, z + .008f);
    const int count = w > 3 ? 3 : 2;
    for (int i = 1; i < count; ++i) {
      const float x = lerp(l, u, (float)i / count);
      m.box({x, (sill + H) * .5f, z}, {.024f, (H - sill) * .5f, .035f});
    }
  }
  // Alumni Hall, Western. Two bays to the left of the canopy bend,
  // three across the two angled walls to the right (one spans the join).
  static void alumniEntry(MB &m, float w, float H, bool fine, bool left) {
    const bool hedge = !left && w < 8.25f;
    const Finish trim = S(0xa9a397, M_STONE, .85f), bronze = S(0x453a36, M_METAL, .48f),
                 steel = S(0xaaaead, M_METAL, .45f);
    m.st = S(0x948575, M_BRICK, .94f, 0, .65f);
    flatWall(m, 0, w, -.38f, H + .6f);
    m.st = trim;
    m.box({w * .5f, H + .53f, 0}, {w * .5f, .11f, .2f});
    const auto pier = [&](float x) {
      m.box({x, (H + 4.8f) * .5f, .22f}, {.19f, (H - 3.5f) * .5f, .31f});
      m.box({x, (H + 4.8f) * .5f, .5f}, {.075f, (H - 3.36f) * .5f, .12f});
    };
    if (left || hedge) pier(.22f);
    pier(w * (left ? .5f : hedge ? 2.f / 3 : 1.f / 3));
    if (!hedge) pier(w - .22f);
    // The two pairs of doors and the high windows have their own spacing.
    for (float x : {.22f, w * .5f, w - .22f}) {
      m.box({x, 1.91f, .14f}, {.23f, 2.07f, .22f});
      m.box({x, 3.91f, .16f}, {.28f, .11f, .26f});
    }
    m.st = bronze;
    m.box({w * .5f, 3.69f, .14f}, {w * .5f, .42f, .22f});
    for (float x : {.25f * w, .75f * w}) {
      const float a = w * .25f - .29f;
      if (hedge) {
        // High windows at the planting strip between the two banks of doors.
        m.st = trim;
        m.box({x, 1.69f, .054f}, {a + .06f, .09f, .146f});
        libraryPane(m, x - a, x + a, 1.76f, 3.3f, .074f, w * .5f, 0);
        m.st = bronze;
        for (int i = -2; i <= 2; ++i)
          m.box({x + a * .5f * i, 2.53f, .104f}, {.036f, .77f, .05f});
        continue;
      }
      libraryPane(m, x - a, x + a, .09f, 3.3f, .074f, w * .5f, 0);
      m.st = bronze;
      for (float dx : {-a, -1.06f, 0.f, 1.06f, a})
        m.box({x + dx, 1.67f, .1f}, {.045f, 1.67f, .06f});
      for (float y : {.12f, 2.37f, 3.28f})
        m.box({x, y, .11f}, {a, .079f, .059f});
      if (!fine) continue;
      m.st = steel;
      m.box({x, 1.01f, .18f}, {1.078f, .061f, .044f});
      for (float dx : {-.135f, .135f})
        m.box({x + dx, 1.08f, .225f}, {.025f, .27f, .032f});
    }
  }
  // Museum of Ontario Archaeology. The shorter block on the north side
  // carries a pair of glass doors with sidelights under the brown panels.
  void archaeologyEntry(MB &m, float w, float H, float base, bool fine) {
    const float c = w * .5f, edge = c - .09f;
    const Finish steel = S(0xbec1bb, M_METAL, .44f), sill = S(0x969285, M_STONE, .85f);
    libraryPane(m, 0, w, 0, H, .025f, c, 0);
    m.st = steel;
    for (float x : {.065f, c - 1.153f, c - .053f, c + .053f, c + 1.153f, w - .065f})
      m.box({x, H * .5f, .063f}, {.05f, H * .5f, .048f});
    for (float y : {.087f, 1.07f, H - .066f})
      m.box({c, y, .062f}, {edge, .055f, .043f});
    for (float dir : {-1.f, 1.f}) {
      m.box({c + dir * (c + 1.15f) * .5f, 1.07f, .079f}, {(c - 1.15f) * .5f, .17f, .038f});
      if (!fine) continue;
      const float x = c + dir * .187f;
      m.box({x, 1.23f, .189f}, {.022f, .207f, .023f});
      for (float y : {1.04f, 1.42f}) m.box({x, y, .13f}, {.022f, .022f, .063f});
    }
    m.st = sill;
    m.box({c, .091f, .15f}, {c, .075f, .166f});
    // A level walk between the two planted beds in place of the stairs.
    const auto slab = [&](vec3 lo, vec3 hi) {
      m.st = sill;
      m.bbox(lo, hi);
      if (fine) lumpSolid(m.X, lo, hi, SF_CONCRETE);
    };
    // The west side of the drive rises above the threshold. Follow
    // the grade across the walk, with a short return to the asphalt.
    slab({0, -.38f, .1f}, {w, .132f, 3.74f});
    if (fine) {
      const auto walk = [&](int i, int j) {
        const float x = w * i / 8, z = .136f + .52f * j;
        const float y = gTown.lift(xform(m.X, {x, 0, z})) - base;
        return vec3{x, std::max(.15f, y + .053f), z};
      };
      const vec3 drop{0, .32f, 0};
      for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 7; ++j) {
          const vec3 a = walk(i, j), b = walk(i, j + 1), d = walk(i + 1, j), e = walk(i + 1, j + 1);
          m.quad(a, b, e, d);
          if (!j) m.quad(d, d - drop, a - drop, a);
          if (j == 6) m.quad(b, b - drop, e - drop, e);
        }
      // Galvanized handrails just inside the beds.
      m.st = steel;
      for (float x : {.22f, w - .22f}) {
        for (float z : {.56f, 2.01f, 3.46f})
          m.cyl({x, .135f, z}, {x, 1.09f, z}, .026f, .026f, 8);
        for (float y : {.55f, 1.09f})
          m.cyl({x, y, .536f}, {x, y, 3.484f}, .028f, .028f, 8);
      }
    }
    Rng rng(1600);
    for (float x : {-.39f, w + .39f}) {
      slab({x - .4f, -.38f, 0}, {x + .4f, .78f, 3.64f});
      if (!fine) continue;
      m.st = S(0x574939, M_PLAIN, .93f);
      m.box({x, .781f, 1.82f}, {.302f, .012f, 1.69f});
      for (int j = 0; j < 7; ++j) {
        const float z = .37f + .48f * j, r = rng.r(.19f, .38f);
        m.st = S(0x40552c, M_PLAIN, .93f);
        m.ball({x, .8f, z}, {.185f, r * .65f, .21f}, 7, 4);
        foliage(m, {x, .83f, z}, {.32f, r + .08f, .34f}, 142, rng, .127f);
      }
    }
  }
  // The north entrance of Cronyn Observatory. The door and high window
  // are separate parts. Dress their reveals and carry the stone to the rail.
  static void cronynEntry(MB &m, float w, float H, float par, bool fine) {
    const float c = w * .5f - .06f, roof = H + par;
    const Finish stone = S(0x968779, M_STONE, .88f), sill = S(0xb0a38c, M_STONE, .81f),
                 shadow = S(0x71665b, M_STONE, .89f), iron = S(0x393534, M_METAL, .52f);
    m.st = stone;
    for (float s : {-1.f, 1.f}) {
      const float x = c + 1.31f * s;
      m.box({x, 4.7f, .116f}, {.243f, 4.7f, .171f});
      m.box({c + 1.92f * s, 5.96f, .06f}, {.348f, 2.94f, .083f});
      m.box({c + 2.36f * s, 4.61f, .12f}, {.102f, 4.61f, .105f});
      m.box({x, 3.29f, .32f}, {.196f, 1.28f, .13f});
      m.st = sill;
      for (float y : {.32f, 3.16f, 5.42f, 8.78f, 9.36f})
        m.box({x, y, .22f}, {.286f, .092f, .161f});
      m.box({x, 9.37f, .22f}, {.31f, .058f, .172f});
      m.cyl({x, 9.412f, .21f}, {x, roof + .54f, .21f}, .158f, .056f, 6);
      m.st = stone;
      for (float dx : {1.93f, 3.83f}) {
        const float a = c + s * dx;
        m.box({a, 1.52f, .119f}, {.294f, 1.44f, .136f});
        m.box({a, 2.92f, .167f}, {.36f, .153f, .19f});
        m.cyl({a, 3.05f, .15f}, {a, 3.64f, .15f}, .36f, .061f, 4);
      }
      if (!fine) continue;
      m.st = iron;
      m.box({x, 1.69f, .45f}, {.059f, .346f, .06f});
      m.box({x, 1.72f, .51f}, {.127f, .188f, .115f});
      m.st = S(0xe4c580, M_PLAIN, .5f, .22f);
      flatWall(m, x - .077f, x + .077f, 1.59f, 1.86f, .632f);
      m.st = stone;
    }
    m.box({c, 3.96f, .082f}, {1.123f, 1.48f, .124f});
    for (float y : {2.45f, 2.64f, 3.61f, 5.41f, 7.84f}) {
      m.st = shadow;
      m.box({c, y - .08f, .22f}, {1.11f, .049f, .071f});
      m.st = sill;
      m.box({c, y, .23f}, {1.13f, .065f, .095f});
    }
    for (float s : {-1.f, 1.f})
      for (float y : {8.26f, 8.51f})
        strut(m, {c, y, .177f}, {c + s * 2.37f, y - .61f, .177f}, .079f, .096f);
    if (!fine) return;
    m.st = stone;
    for (int i = -1; i <= 1; ++i) {
      const float x = c + i * .64f;
      m.box({x, 4.46f, .196f}, {.235f, .61f, .069f});
      disc(m, x, 5.04f, .15f, .281f, sill, 8);
    }
    for (int i = -2; i <= 2; ++i)
      m.box({c + i * .336f, 6.6f, .177f}, {.023f, .902f, .024f});
    for (float y : {6.17f, 7.04f})
      m.box({c, y, .174f}, {1.042f, .022f, .021f});
    m.st = S(0xa4a4a1, M_METAL, .45f);
    for (int i = -4; i <= 4; ++i)
      m.box({c + i * .99f, roof + .32f, -.18f}, {.022f, .34f, .022f});
    m.box({c, roof + .66f, -.18f}, {3.99f, .023f, .023f});
  }
  // Dominion Public Building. The narrow end faces Richmond. Five window
  // recesses carry up through the shaft, with a shorter row under the attic.
  static void dominionWall(MB &m, const TownLook &k, float w, float H, bool fine) {
    const float c = w * .5f;
    const Finish stone = S(0xb8ab91, M_STONE, .88f), edge = S(0xc8bba2, M_STONE, .83f),
                 jamb = S(0x73634d, M_STONE, .81f), dark = S(0x373533, M_METAL, .57f),
                 glass = S(0x667377, M_PLAIN, .24f);
    const auto pane = [&](float x, float y, float r, float h) {
      m.st = dark;
      flatWall(m, x - r, x + r, y, y + h, .052f);
      m.st = glass;
      flatWall(m, x - r + .083f, x + r - .083f, y + .105f, y + h - .19f, .074f);
      m.st = jamb;
      m.box({x, y + h, .161f}, {r, .088f, .17f});
      m.st = edge;
      m.box({x, y, .167f}, {r, .085f, .18f});
      if (fine) {
        m.st = dark;
        flatWall(m, x - r, x + r, y + .44f, y + .487f, .095f);
      }
    };
    m.st = stone;
    flatWall(m, 0, w, 0, H);
    if (k.is("dominion", "wing")) {
      // The two setbacks behind the tower continue its stone and narrow lights.
      const int rows = H > 10 ? 4 : 2, bays = (int)roundf(w / 3.5f);
      const float pitch = H / rows;
      for (int i = 0; i < bays; ++i) {
        const float x = (i + .5f) * w / bays;
        for (int j = 0; j < rows; ++j)
          pane(x, (j + .21f) * pitch, .61f, pitch * .61f);
        for (float dx : {-.77f, .77f}) {
          m.st = stone;
          m.box({x + dx, H * .5f, .13f}, {.16f, H * .5f, .21f});
        }
      }
      m.st = edge;
      m.box({c, H - .12f, .14f}, {c + .16f, .16f, .27f});
      return;
    }
    if (k.is("dominion", "attic")) {
      m.st = edge;
      for (float y : {.17f, H - .16f}) m.box({c, y, .09f}, {c + .1f, .13f, .23f});
      m.box({c, H, -.43f}, {1.58f, .62f, .86f});
      m.box({c, H + .65f, -.46f}, {1.11f, .21f, .67f});
      if (fine) {
        for (float x = .39f; x < w - .2f; x += .31f)
          m.box({x, 1.18f, .078f}, {.084f, .65f, .087f});
        m.st = jamb;
        m.cyl({c, H + .85f, -.39f}, {c, H + 1.53f, -.39f}, .48f, .11f, 8);
        m.ball({c, H + 1.63f, -.39f}, {.19f, .26f, .19f}, 8, 6);
      }
      return;
    }
    const bool shaft = k.is("dominion", "shaft");
    for (int i = -2; i <= 2; ++i) {
      const float x = c + 1.86f * i;
      if (shaft) {
        for (int j = 0; j < 5; ++j) pane(x, 3.02f + j * 4.29f, .62f, 2.61f);
        pane(x, 25.16f, .62f, 2.21f);
        m.st = jamb;
        m.box({x, 1.18f, .065f}, {.55f, .55f, .09f});
        m.st = edge;
        m.box({x, 1.18f, .14f}, {.45f, .45f, .08f});
        if (fine) disc(m, x, 1.18f, .31f, .246f, stone, 8);
      } else pane(x, 7.25f, .62f, 2);
    }
    m.st = stone;
    for (int i = 0; i < 6; ++i)
      m.box({c + (i - 2.5f) * 1.86f, shaft ? H * .5f : 8.21f, .135f},
            {.311f, shaft ? H * .5f : 1.28f, .19f});
    if (shaft) {
      for (float s : {-1.f, 1.f}) {
        const float x = c + s * 7.28f;
        m.st = stone;
        m.box({x, H * .5f, .07f}, {2.33f, H * .5f, .26f});
        m.box({x + s * .49f, 11.23f, .29f}, {1.57f, 11.23f, .47f});
        m.st = edge;
        m.box({x + s * .49f, 22.38f, .41f}, {1.69f, .48f, .46f});
        if (fine) for (int i = -2; i <= 2; ++i)
          m.box({x + s * .49f + i * .53f, 22.05f, .71f}, {.17f, 1.02f - .17f * abs(i), .24f});
      }
      m.st = edge;
      for (float y : {2.12f, 23.73f, H - .23f})
        m.box({c, y, .18f}, {y > 23 ? c : 4.97f, .17f, .24f});
      return;
    }
    m.st = S(0x514c46, M_STONE, .75f);
    m.box({c, .45f, .08f}, {c, 1.02f, .24f});
    m.st = edge;
    m.box({c, 6.74f, .23f}, {9.65f, .16f, .34f});
    for (float s : {-1.f, 1.f}) {
      const float x = c + s * 5.63f;
      for (float d : {1.63f, 3.23f}) pane(c + s * d, 1.61f, .69f, 3.38f);
      m.st = stone;
      m.box({c + s * 7.28f, 8.16f, .07f}, {2.33f, 1.34f, .26f});
      m.box({c + s * 7.77f, 8.15f, .29f}, {1.57f, 1.35f, .47f});
      m.st = jamb;
      m.box({c + s * 7.77f, 7.08f, .51f}, {1.62f, .19f, .29f});
      // Recessed entries on either side of the name, with metal surrounds.
      const float door = c + s * (c - 2.61f);
      m.st = dark;
      m.box({door, 3.68f, .16f}, {2.17f, 3.73f, .28f});
      m.st = glass;
      for (float u : {door - .66f, door + .66f})
        flatWall(m, u - .58f, u + .58f, .25f, 3.69f, .47f);
      m.st = jamb;
      m.box({door, 4.07f, .41f}, {1.59f, .28f, .34f});
      pane(c + s * 11.27f, 2.05f, .55f, 2.94f);
      pane(c + s * 11.27f, 7.25f, .55f, 2);
      if (fine) {
        m.st = S(0x47574f, M_METAL, .54f);
        m.box({x, 5.63f, .36f}, {.099f, .093f, .42f});
        m.cyl({x, 4.28f, .71f}, {x, 5.65f, .71f}, .056f, .056f, 6);
        m.cyl({x, 4.26f, .71f}, {x, 4.59f, .71f}, .31f, .084f, 6);
        m.cyl({x, 3.04f, .71f}, {x, 3.38f, .71f}, .084f, .31f, 6);
        m.st = S(0xb3c8ba, M_PLAIN, .59f);
        m.cyl({x, 3.37f, .71f}, {x, 4.28f, .71f}, .26f, .26f, 6);
      }
    }
    shopName(m, "DOMINION PUBLIC BUILDING", 0, c, 5.77f, .193f, 9.36f, .81f, 0x322f2c, 0, false);
  }
  // Dufferin Avenue. The north portico has two pairs of free-standing
  // columns and a small clock above the fanlight at number 255.
  void dufferinWall(MB &m, float w, float H, float par, float base, bool fine) {
    const bool entry = w < 20;
    const int bays = entry ? 3 : 6;
    const float pitch = w / bays, c = w * .5f;
    const Finish stone = S(0xbcae99, M_STONE, .86f), cap = S(0xd3c5ae, M_STONE, .81f),
                 seam = S(0x726553, M_STONE, .9f), frame = S(0x43342d, M_METAL, .51f),
                 glass = S(0x657176, M_PLAIN, .24f), dark = S(0x222229, M_PLAIN, .29f);
    m.st = stone;
    flatWall(m, 0, w, -.4f, H + par);
    for (float y : {6.28f, H - 2.1f, H - 1.65f, H + par - .23f}) {
      m.st = cap;
      m.box({c, y, .22f}, {c, .17f, .52f});
    }
    if (fine) {
      m.st = seam;
      for (int j = 1; j < 12; j++) {
        const float y = .51f * j;
        flatWall(m, 0, w, y, y + .018f, .021f);
        for (float x = (j % 2 ? .5f : 1.f) * pitch * .5f; x < w - .05f; x += pitch * .5f)
          flatWall(m, x, x + .017f, y - .51f, y, .021f);
      }
    }
    const auto pane = [&](float x, float y, float r, float h, bool upper) {
      m.st = frame;
      flatWall(m, x - r, x + r, y, y + h, .049f);
      m.st = upper ? glass : S(0x3b4549, M_PLAIN, .26f);
      flatWall(m, x - r + .068f, x + r - .068f, y + .09f, y + h - .09f, .071f);
      if (!fine) return;
      m.st = frame;
      if (upper) for (float a : {x - r * .43f, x + r * .43f})
        m.box({a, y + h * .5f, .102f}, {.057f, h * .5f, .037f});
      flatWall(m, x - r, x + r, y + h * .55f, y + h * .55f + .05f, .106f);
      m.st = cap;
      m.box({x, y - .05f, .075f}, {r + .09f, .06f, .14f});
    };
    for (int i = 0; i < bays; i++) {
      const float x = entry ? c + (i - 1) * 6.18f : pitch * (i + .5f);
      for (int j = 0; j < 3; j++)
        pane(x, 6.61f + 4.46f * j, entry ? 1.64f : pitch * .36f, 2.74f, true);
      if (!entry || i != 1) for (float u : {x - .87f, x + .87f}) {
        pane(u, 2.04f, .58f, 2.73f, false);
        pane(u, .19f, .58f, 1.04f, false);
      }
    }
    for (int i = 0; i < (entry ? 4 : bays + 1); i++) {
      const float x = entry ? c + (i < 2 ? -1 : 1) * (i == 0 || i == 3 ? 3.55f : 2.19f)
                            : clampf(pitch * i, .52f, w - .52f);
      m.st = cap;
      m.cyl({x, 6.56f, .13f}, {x, 18.93f, .13f}, .49f, .42f, fine ? 20 : 8, false);
      m.box({x, 6.59f, .27f}, {.59f, .15f, .43f});
      m.box({x, 19.59f, .25f}, {.68f, .15f, .51f});
      m.cyl({x, 18.88f, .13f}, {x, 19.47f, .13f}, .47f, .69f, 10);
      if (!fine) continue;
      for (float y : {6.83f, 6.98f, 18.83f, 19.3f})
        m.cyl({x, y, .13f}, {x, y + .083f, .13f}, y < 10 ? .55f : .51f, y < 10 ? .52f : .59f, 14);
      for (int j = -4; j <= 4; j++) {
        const vec3 d{sinf(j * .35f), 0, cosf(j * .35f)};
        m.cyl(vec3{x, 7, .13f} + d * .486f, vec3{x, 18.84f, .13f} + d * .417f, .026f, .023f, 5, false);
      }
    }
    if (!entry) return;
    m.st = cap;
    for (float x : {c - 4.23f, c + 4.23f})
      m.box({x, 13.12f, .025f}, {.29f, 6.74f, .29f});
    for (float y : {6.48f, 19.86f, 21.6f})
      m.box({c, y, .28f}, {4.45f, .19f, .62f});
    // Raised segmental pediment, filled back to the parapet.
    for (int j = 0; j < 24; j++) {
      const auto edge = [&](int k) {
        const float a = (k - 12) * .052f;
        return vec3{c + 7.42f * sinf(a), H + par - 6.93f + 7.42f * cosf(a), .69f};
      };
      const vec3 a = edge(j), b = edge(j + 1);
      m.st = stone;
      m.quad({a.x, 21.64f, .59f}, {b.x, 21.64f, .59f}, b, a);
      m.quad(a, b, b - vec3{0, 0, .82f}, a - vec3{0, 0, .82f});
      m.st = cap;
      strut(m, a, b, .16f, .16f, true);
      if (fine) m.box({a.x, a.y - .28f, .71f}, {.076f, .107f, .12f});
    }
    // Wide arch with a semicircular fanlight and radiating joints.
    disc(m, c, 3.67f, 1.56f, .11f, dark, 40);
    m.st = dark;
    flatWall(m, c - 1.56f, c + 1.56f, .78f, 3.67f, .13f);
    for (float sign : {-1.f, 1.f}) {
      pane(c + sign * 3.1f, 2.32f, .45f, 2.21f, false);
      m.st = cap;
      m.box({c + sign * 1.85f, 2.28f, .07f}, {.29f, 1.39f, .088f});
    }
    const vec3 hub{c, 3.67f, .21f};
    for (int i = 0; i < 16; ++i) {
      const auto ray = [&](float k) { return vec3{cosf(k * PI / 16), sinf(k * PI / 16), 0}; };
      const vec3 a = ray(i + .017f), b = ray(i + .983f);
      m.st = cap;
      m.quad(hub + a * 1.56f, hub + a * 2.14f, hub + b * 2.14f, hub + b * 1.56f);
      m.st = frame;
      strip(m, hub + a * 1.51f, hub + b * 1.51f, {0, 0, 1}, .093f);
      if (fine && i % 2 == 0) strip(m, hub, hub + a * 1.51f, {0, 0, 1}, .05f);
    }
    m.st = cap;
    m.box({c, 6.84f, .63f}, {1.51f, .18f, .35f});
    for (float s : {-1.f, 1.f})
      strut(m, {c + s * 1.27f, 7, .7f}, {c + s * .34f, 7.62f, .7f}, .16f, .16f, true);
    const vec3 pin{c, 7.65f, .98f};
    disc(m, c, pin.y, .75f, .87f, cap, 32);
    disc(m, c, pin.y, .56f, .91f, dark, 32);
    disc(m, c, pin.y, .47f, .94f, S(0xfffaec, M_PLAIN, .53f), 32);
    m.st = dark;
    if (fine) for (int j = 0; j < 12; ++j) {
      const vec3 d{cosf(j * TAU / 12), sinf(j * TAU / 12), 0};
      strip(m, pin + d * .35f, pin + d * .43f, {0, 0, 1}, .033f);
    }
    clockHands(m, pin + vec3{0, 0, .014f}, .27f, .38f, .058f);
    disc(m, c, pin.y, .044f, 1.02f, dark, 10);
    for (int j = 0; j < 6; j++) {
      const vec3 lo{c - 2.06f, j ? j * .15f : -.65f, 0}, hi{c + 2.06f, (j + 1) * .15f, 3.5f - .4f * j};
      m.st = stone;
      m.bbox(lo, hi, 0);
      if (fine) lumpSolid(m.X, {lo.x, -.65f, 0}, hi, SF_CONCRETE);
    }
    if (!fine) return;
    // Start under the treads where the lawn rises and end inside the sidewalk.
    const auto walk = [&](float x, int j) {
      const float z = 1.52f + j * .61f;
      return vec3{x, gTown.lift(xform(m.X, {x, 0, z})) - base + .086f, z};
    };
    const vec3 drop{0, .22f, 0};
    for (int j = 0; j < 8; j++) {
      const vec3 a = walk(c - 2.06f, j), b = walk(c - 2.06f, j + 1),
                 d = walk(c + 2.06f, j), e = walk(c + 2.06f, j + 1);
      m.quad(a, b, e, d);
      m.quad(a, a - drop, b - drop, b);
      m.quad(e, e - drop, d - drop, d);
      if (j == 7) m.quad(b, b - drop, e - drop, e);
    }
    m.st = frame;
    for (float x : {c - 1.49f, c - 1, c, c + 1, c + 1.49f})
      m.box({x, 2.25f, .18f}, {.058f, 1.38f, .075f});
    for (float y : {1.15f, 3.26f, 3.46f, 3.65f}) m.box({c, y, .18f}, {1.55f, .089f, .075f});
    m.st = S(0xab9057, M_METAL, .38f);
    for (float x : {c - .095f, c + .095f}) m.box({x, 1.75f, .27f}, {.041f, .37f, .036f});
    shopName(m, "255", 0, c, 3.47f, .269f, .46f, .146f, 0xdbc185, .03f);
    for (float sign : {-1.f, 1.f}) {
      const float x = c + 2.46f * sign;
      m.st = stone;
      m.box({x, .24f, 1.79f}, {.395f, .84f, 1.79f});
      lumpSolid(m.X, {x - .395f, -.6f, 0}, {x + .395f, 1.08f, 3.58f}, SF_CONCRETE);
      m.st = cap;
      m.box({x, 1.08f, 1.79f}, {.431f, .093f, 1.82f});
      // Black iron balusters, a sloping handrail and two lamp standards.
      m.st = frame;
      const float u = c + 1.89f * sign;
      strut(m, {u, 1.86f, 1.39f}, {u, 1.1f, 3.51f}, .026f, .026f);
      for (float z : {1.4f, 3.22f})
        m.box({u, z < 2 ? 1.38f : .59f, z}, {.03f, z < 2 ? .48f : .62f, .03f});
      for (float dx : {-.133f, .133f})
        m.box({x + dx, 2.22f, 3.12f}, {.032f, 1.07f, .032f});
      m.box({x, 3.26f, 3.12f}, {.218f, .047f, .22f});
      m.cyl({x, 3.3f, 3.12f}, {x, 3.49f, 3.12f}, .27f, .054f, 8);
      m.ball({x, 3.53f, 3.12f}, {.065f, .085f, .065f}, 6, 4);
      m.st = S(0xd3d2c6, M_PLAIN, .39f);
      m.ball({x, 3, 3.12f}, {.134f, .218f, .134f}, 10, 6);
    }
    // Short poles above the door, with the cloth hanging in folds.
    for (float x : {c - 6.16f, c - 3.09f, c + 3.09f, c + 6.16f}) {
      const float y = fabsf(c - x) < 4 ? 4.74f : 6.44f;
      const vec3 a{x, y, .17f}, b{x + .12f, y + 2.52f, 1.62f};
      m.st = frame;
      m.cyl(a, b, .027f, .019f, 6);
      const auto fold = [&](float t, float u) {
        const float wave = sinf(8 * t + x) * t;
        return b + vec3{.51f * u - .33f * t + .13f * wave, -2.02f * t - .15f * u, .26f * u + .22f * wave};
      };
      for (int i = 0; i < 8; i++) {
        m.st = S(i < 2 || i >= 6 ? 0xbc1223 : 0xefece8, M_CLOTH, .86f);
        const float l = i * .125f, r = l + .125f;
        const vec3 p = fold(l, 0), q = fold(l, 1), u = fold(r, 1), v = fold(r, 0);
        m.quad(p, q, u, v), m.quad(v, u, q, p);
      }
      for (float face : {-.014f, .014f})
        mapleOnCloth(m, face, [&](float dx, float dy) {
          return fold(.5f + dx * .258f, .5f + dy * .51f) + vec3{0, 0, face};
        });
    }
  }
  // Springbank waterworks. A triangular window above the date stone on
  // the river wing and a painted date on the later steam house.
  static void pumpGable(MB &m, float c, float H, bool steam, bool fine, Finish brick) {
    const Finish paint = S(0xdcd9cb, M_PLAIN, .8f), red = S(0x652933, M_PLAIN, .72f);
    const float a = steam ? 3.24f : 2.84f, peak = H + a;
    const auto triangle = [&](float y, float r, float z, Finish f) {
      m.st = f;
      const auto pt = [&](float x, float h) { return m.vert({x, h, z}, {0, 0, 1}, {x, h}); };
      const auto i = pt(c - r, y);
      pt(c + r, y);
      pt(c, y + r);
      m.tri(i, i + 1, i + 2);
    };
    triangle(H - .15f, a + .15f, .19f, brick);
    for (float s : {-1.f, 1.f}) {
      const vec3 tip{c, peak, .56f}, foot{c + s * a, H, .56f}, back{0, 0, steam ? -7.f : -5.f};
      m.st = S(0x653735, M_METAL, .66f);
      if (s > 0) m.quad(tip, foot, foot + back, tip + back);
      else m.quad(foot, tip, tip + back, foot + back);
      m.st = paint;
      strut(m, tip, foot, .161f, .145f);
      if (fine) {
        const vec3 edge{0, .074f, .154f};
        strut(m, tip + edge, foot + edge, .046f, .054f);
        for (float t : {.41f, .72f, .97f}) {
          const vec3 q = tip + (foot - tip) * t;
          disc(m, q.x, q.y - .13f, .186f, .664f, paint, 10);
          disc(m, q.x, q.y - .2f, .04f, .682f, red, 8);
        }
      }
    }
    triangle(peak - 1.39f, 1.29f, .42f, paint);
    triangle(peak - 1.28f, 1, .44f, steam ? red : leaded());
    if (steam && fine) shopName(m, "1881", 10, c, peak - 1.018f, .47f, 1.06f, .3f, 0xede6da, 0, false);
    arch(m, c, H + .1f, 1.24f, 1.22f, .216f, red);
    arch(m, c, H + .17f, 1.09f, 1.06f, .237f, S(0xbca98c, M_STONE, .9f));
  }
  static void pumpWall(MB &m, const TownLook &k, float w, float H, vec3 r, bool fine, unsigned wall) {
    const Finish brick = townMat(k, wall), paint = S(0xdcd9cb, M_PLAIN, .81f);
    const Finish red = S(0x782830, M_WOOD, .72f), stone = S(0xc3b496, M_STONE, .91f);
    // The outline of the connecting building also runs under the two
    // hipped roofs. Put windows only on the outermost wall at each bay.
    const bool link = k.is("pump", "link"), river = k.is("pump", "river");
    const bool east = river && w > 14 && facesBearing(r, 94);
    const bool south = link && w > 10 && facesBearing(r, 165);
    const float top = south ? 5.4f : H;
    m.st = brick;
    if (link) flatWall(m, 0, w, -.39f, top);
    else m.bbox({-.08f, -.39f, -.18f}, {w + .08f, top, .106f}, 0);
    // Close the small projection beyond the hip of the steam house.
    if (south) m.bbox({0, H - .08f, -1.87f}, {w, top, -.014f}, 0);
    if (!link || south) {
      m.st = paint;
      m.box({w * .5f, top - .054f, .196f}, {w * .5f + .16f, .117f, .33f});
      m.box({w * .5f, top - .24f, .16f}, {w * .5f + .12f, .079f, .21f});
    }
    if (east || south) pumpGable(m, w * (east ? .625f : .5f), top, south, fine, brick);
    if (link && !south && !(w > 5 && w < 6.6f)) return;
    if (k.is("pump", "steam") && facesBearing(r, 170)) return;
    const int n = south ? 5 : std::max(1, (int)roundf(w / 3.8f));
    for (int j = 0; j < n; ++j) {
      const bool door = south && j == 2, wide = east && j == 2;
      const float x = (j + .5f) * w / n, a = wide ? 1.19f : door ? .85f : .594f;
      const float base = door ? .09f : 1.04f, h = 4.03f - base;
      arch(m, x, base, 2 * a + .39f, h + .24f, .212f, stone, false);
      arch(m, x, base, 2 * a + .16f, h + .11f, .24f, red, false);
      arch(m, x, base, 2 * a, h, .26f, leaded(), false);
      m.st = stone;
      m.box({x, base - .033f, .187f}, {a + .25f, .084f, .185f});
      m.st = door || wide ? red : S(0x53232a, M_WOOD, .65f);
      if (door || wide) flatWall(m, x - a, x + a, base, 4 - a, .282f);
      if (fine) {
        m.box({x, (4 + base) * .5f, .3f}, {.036f, (4 - base) * .5f, .036f});
        for (float y : {2.08f, 4 - a}) m.box({x, y, .3f}, {a, .042f, .033f});
        m.st = paint;
        for (float d : {-1.f, 1.f}) {
          const float u = x + d * (a + .27f);
          strut(m, {u, top - .64f, .15f}, {u, top - .176f, .45f}, .054f, .056f);
        }
      }
    }
  }
  // Continue a stone landing down a sloping lawn. Sample across the
  // approach as well as in the middle, half a stride beyond the edge.
  // Give each extra tread the same solid as its visible stone.
  vec2 porchSteps(MB &m, float base, bool fine, float x, float half, float z, float top) {
    for (int i = 0; i < 12; ++i) {
      float low = top;
      for (float dx : {-.8f * half, 0.f, .8f * half})
        low = std::min(low, gTown.lift(xform(m.X, {x + dx, 0, z + .26f})) - base);
      if (top - low <= .18f) break;
      top -= (top - low) / ceilf((top - low) / .18f);
      const vec3 a{x - half, low - .38f, z}, b{x + half, top, z + .36f};
      m.bbox(a, b);
      if (fine) hold(m, a, b, SF_CONCRETE, false);
      z = b.z;
    }
    return {z, top};
  }
  // Banting House. The gable is on Adelaide, and the veranda turns
  // the corner towards the square. The east addition has a flat roof.
  void bantingWall(MB &m, int e, float w, float H, float base, bool fine) {
    const Finish buff = S(0xc6b18c, M_BRICK, .84f, 0, .81f), cream = S(0xf3efde, M_WOOD, .78f),
                 sash = S(0x292729, M_WOOD, .76f), glass = S(0x24333d, M_METAL, .24f),
                 slate = S(0x393f4f, M_ROOF, .84f), sill = S(0x948676, M_STONE, .81f);
    m.st = buff;
    flatWall(m, 0, w, -.65f, H);
    auto window = [&](float x, float y, float b, float h, float z = 0.f) {
      m.st = sash;
      m.box({x, y, z + .035f}, {b + .05f, h + .06f, .049f});
      m.st = glass;
      flatWall(m, x - b, x + b, y - h, y + h, z + .09f);
      m.st = sash;
      m.box({x, y + .31f * h, z + .107f}, {b, .031f, .021f});
      m.st = sill;
      m.box({x, y - h - .09f, z + .063f}, {b + .135f, .05f, .103f});
    };
    if (e <= 2) {
      m.st = sill;
      m.box({w * .5f, H, .01f}, {w * .5f + .055f, .094f, .092f});
      for (float y : {1.86f, 4.81f}) {
        const float end = e == 1 ? w - 1.57f : w * .5f;
        window(end, y, e == 1 ? 1.53f : w * .41f, .78f);
        m.st = sash;
        m.box({end, y, .109f}, {.033f, .78f, .03f});
      }
      return;
    }
    m.st = cream;
    m.box({w * .5f, H - .083f, .14f}, {w * .5f + .26f, .135f, .29f});
    if (e == 5) {
      for (float x = 2.21f; x < w - 1; x += 4.31f)
        for (float y : {2.32f, 5.16f}) window(x, y, .489f, .836f);
      return;
    }
    if (e == 3) {
      window(4.48f, 5.19f, .415f, .756f);
      window(3.83f, 2.31f, .53f, .91f);
      // Projecting south bay, with a hipped return under the chimney.
      m.st = buff;
      m.bbox({5.59f, -.61f, -.09f}, {w, H, 1.1f});
      if (fine) hold(m, {5.59f, 0, 0}, {w, H, 1.1f}, SF_CONCRETE, false);
      for (float x : {7.21f, 11.9f})
        for (float y : {2.29f, 5.19f}) window(x, y, .496f, .82f, 1.1f);
      m.st = cream;
      m.box({(5.59f + w) * .5f, H - .083f, .65f}, {(w - 5.59f) * .5f + .36f, .135f, .82f});
      m.st = slate;
      const vec3 a{5.22f, H, 1.48f}, b{w + .37f, H, 1.48f}, c{6.61f, H + 3.33f, -3.33f}, d{w - 1.11f, H + 3.33f, -3.33f};
      m.quad(a, b, d, c);
      m.quad({a.x, H, -4}, a, c, c);
      m.quad(b, {b.x, H, -4}, d, d);
      m.st = buff;
      m.box({9.57f, H - 1.238f, .917f}, {.36f, 4.39f, .317f});
      for (int i = 0; i < 4; ++i)
        m.box({9.57f, H + 3.16f + .087f * i, .917f}, {.381f + .04f * i, .048f, .338f + .04f * i});
      return;
    }
    const float c = w * .5f, door = 3.72f, deck = 1.15f;
    window(1.68f, 2.35f, .693f, .91f);
    window(1.68f, 5.17f, .482f, .79f);
    window(w - 1.81f, 5.17f, .283f, .79f);
    m.st = S(0x704329, M_WOOD, .73f);
    m.box({door, 2.29f, .042f}, {.635f, 1.17f, .059f});
    m.st = glass;
    flatWall(m, door - .443f, door + .443f, 1.89f, 2.98f, .11f);
    flatWall(m, door - .50f, door + .50f, 3.11f, 3.32f, .11f);
    ridge(m.X * mYaw(.5f * PI), -13.36f, .161f, -c, c + .19f, H + .1f, 4.09f, slate, cream, .21f);
    m.st = cream;
    if (fine) for (int i = 1; i <= 21; ++i) {
      const float b = c * (1 - i / 22.f);
      m.box({c, H + .106f + .185f * i, .17f}, {b, .013f, .014f});
    }
    for (float d : {-1.f, 1.f})
      strut(m, {c + d * (c + .385f), H - .11f, .257f}, {c, H + 4.151f, .257f}, .19f, .19f, true);
    disc(m, c, H + 2.467f, .502f, .197f, cream);
    disc(m, c, H + 2.467f, .328f, .21f, glass);
    m.st = cream;
    m.box({c, H + 1.63f, .215f}, {1.283f, .878f, .047f});
    for (float y : {.745f, 2.506f}) m.box({c, H + y, .291f}, {1.372f, .058f, .088f});
    for (int i = -1; i <= 1; i++) {
      const float x = c + i * .749f;
      m.st = glass;
      flatWall(m, x - .293f, x + .293f, H + .878f, H + 2.377f, .268f);
      m.st = cream;
      m.box({x, H + 1.64f, .285f}, {.294f, .03f, .022f});
    }
    // Wraparound deck and pediment over the stair.
    const float end = w + 1.77f, l = door - 1.2f, r = door + 1.2f;
    m.st = cream;
    auto landing = [&](vec3 a, vec3 b) {
      m.bbox(a, b);
      if (fine) hold(m, a, b, SF_WOOD, false);
    };
    landing({l, -.58f, 0}, {end, deck, 2.08f});
    landing({w, -.58f, -5.6f}, {end, deck, 0});
    const vec2 foot = porchSteps(m, base, fine, door, 1.2f, 2.08f, deck);
    if (foot.x > 2.1f) for (float x : {l, r}) {
      const vec3 hi{x, deck + .897f, 1.92f}, lo{x, foot.y + .897f, foot.x - .16f};
      m.st = sash;
      strut(m, hi, lo, .103f, .11f);
      m.st = cream;
      m.box({x, foot.y + .46f, lo.z}, {.078f, .46f, .078f});
      m.ball({x, lo.y + .114f, lo.z}, {.105f, .105f, .105f}, 8, 6);
      if (fine) {
        const int n = (int)roundf((lo.z - hi.z) / .18f);
        for (int i = 1; i < n; ++i) {
          const vec3 p = lerp(hi, lo, float(i) / n);
          strut(m, p - vec3{0, 1.02f, 0}, p, .063f, .063f);
        }
        hold(m, {x - .056f, foot.y, hi.z}, {x + .056f, hi.y, lo.z + .08f}, SF_WOOD, false);
      }
    }
    m.bbox({l - .22f, 3.52f, -.05f}, {end + .22f, 3.75f, 2.28f});
    m.bbox({w - .19f, 3.52f, -5.7f}, {end + .22f, 3.75f, -.05f});
    m.st = slate;
    m.quad({l - .22f, 3.75f, 2.28f}, {end + .22f, 3.75f, 2.28f}, {w, 4.09f, -.03f}, {l - .22f, 4.09f, -.03f});
    m.quad({end + .22f, 3.75f, 2.28f}, {end + .22f, 3.75f, -5.7f}, {w, 4.09f, -5.7f}, {w, 4.09f, -.03f});
    ridge(m.X * mYaw(.5f * PI), 0, 2.36f, -door, 1.43f, 3.75f, .586f, slate, cream, .058f);
    m.st = cream;
    for (float d : {-1.f, 1.f})
      strut(m, {door + d * 1.51f, 3.735f, 2.41f}, {door, 4.349f, 2.41f}, .112f, .116f);
    auto column = [&](float x, float z) {
      m.st = cream;
      m.cyl({x, deck, z}, {x, 3.54f, z}, .105f, .084f, 10);
      if (fine) {
        hold(m, {x - .102f, deck, z - .102f}, {x + .102f, 3.54f, z + .102f}, SF_WOOD, false);
        for (float y : {1.24f, 3.419f, 3.492f}) m.box({x, y, z}, {.151f, .042f, .151f});
      }
    };
    auto rail = [&](float x, float z, float dx, float dz) {
      m.st = cream;
      const vec3 lo{x, deck + .104f, z}, hi{x, deck + .897f, z}, along{dx, 0, dz};
      strut(m, lo, lo + along, .079f, .085f);
      if (fine) {
        const int n = (int)(len(along) / .161f);
        for (int i = 1; i < n; ++i)
          strut(m, lo + along * (float(i) / n), hi + along * (float(i) / n), .066f, .07f);
        hold(m, {x - .048f, deck, z - .048f}, {x + dx + .048f, hi.y, z + dz + .048f}, SF_WOOD, false);
      }
      m.st = sash;
      strut(m, hi, hi + along, .103f, .11f);
    };
    const float x = end - .159f;
    for (float dx : {l, r, x}) column(dx, 1.92f);
    column(x, -1.79f);
    column(x, -5.49f);
    rail(r, 1.92f, x - r, 0);
    rail(x, -5.49f, 0, 7.41f);
    rail(l, 0, 0, 1.92f);
    if (fine && foot.x > 2.1f) {
      m.st = S(0xaba49b, M_STONE, .89f);
      auto path = [&](float x, float z) {
        return vec3{x, gTown.lift(xform(m.X, {x, 0, z})) - base + .025f, z};
      };
      for (int i = 0; i < 4; ++i) {
        const float z = foot.x + .57f * i;
        m.quad(path(l, z), path(l, z + .57f), path(r, z + .57f), path(r, z));
      }
    }
    if (fine) {
      Rng rng(442);
      for (float a = r + .37f; a < end + .54f; a += .54f) {
        const float z = rng.r(2.55f, 3.22f);
        leaves(m, {a, gTown.lift(xform(m.X, {a, 0, z})) - base, z}, rng.r(.46f, .85f), true, rng);
      }
    }
  }
  // Eldon House. The path from Ridout curves towards the south veranda.
  void eldonWall(MB &m, float w, float H, float base, bool front, bool fine) {
    const Finish wood = S(0xe7e7df, M_WOOD, .79f), white = S(0xf4f2eb, M_WOOD, .71f),
                 green = S(0x1a342c, M_WOOD, .78f), glass = S(0x253137, M_METAL, .27f),
                 stone = S(0xa59e93, M_STONE, .86f), slate = S(0x50433a, M_ROOF, .89f);
    m.st = wood;
    flatWall(m, 0, w, -.48f, H);
    if (fine) for (int j = 1; j <= 41; ++j)
      m.box({w * .5f, .149f * j, .003f}, {w * .5f, .009f, .015f});
    m.st = white;
    m.box({w * .5f, H - .124f, .061f}, {w * .5f + .14f, .174f, .146f});
    m.box({w * .5f, H + .044f, .092f}, {w * .5f + .25f, .049f, .225f});
    auto sash = [&](float x, float y, float z, float b, float h, bool shutters) {
      m.st = white;
      m.box({x, y, z}, {b + .055f, h + .076f, .061f});
      m.box({x, y - h, z + .07f}, {b + .137f, .051f, .096f});
      m.st = glass;
      flatWall(m, x - b, x + b, y - h, y + h, z + .07f);
      m.st = white;
      m.box({x, y, z + .088f}, {b, .032f, .025f});
      m.box({x, y, z + .089f}, {.023f, h, .027f});
      if (!shutters) {
        if (fine) for (float d : {-1.f, 1.f}) {
          m.box({x + d * b * .5f, y, z + .09f}, {.016f, h, .02f});
          m.box({x, y + d * h * .51f, z + .091f}, {b, .016f, .021f});
        }
        return;
      }
      m.st = green;
      for (float d : {-1.f, 1.f}) {
        const float p = x + d * (b * 1.5f + .159f);
        m.box({p, y, z}, {b * .47f, h, .056f});
        if (fine) for (int i = 1; i < 20; ++i)
          m.box({p, y - h + .1f * i * h, z + .059f}, {b * .423f, .011f, .014f});
      }
    };
    const float c = w * .5f;
    const int n = w > 15 ? 4 : 3;
    for (int i = 0; i < n; ++i) {
      const float x = (i + .5f) * w / n;
      sash(x, 5.085f, .098f, .572f, .969f, true);
      if (!front || i != 1) sash(x, 1.65f, .098f, .627f, 1.051f, true);
    }
    // Hipped shingle roof over the existing veranda slab.
    m.st = slate;
    m.quad({-2.43f, 3.26f, 2.43f}, {w + 2.43f, 3.26f, 2.43f},
           {w, 3.97f, -.03f}, {0, 3.97f, -.03f});
    if (!front) return;
    // Four groups of little panes across the dormer.
    m.st = wood;
    m.bbox({c - 2.78f, H, -4.84f}, {c + 2.78f, H + 1.67f, -.512f});
    for (int i = 0; i < 4; ++i)
      sash(c + (i - 1.5f) * 1.347f, H + 1.009f, -.48f, .576f, .543f, false);
    ridge(m.X * mYaw(.5f * PI), -5.057f, -.25f, -c, 2.99f, H + 1.675f, .716f, slate, wood, .074f);
    m.st = white;
    m.box({c, H + 1.657f, -.287f}, {3.022f, .073f, .21f});
    // Entrance, with side lights and a fanlight over the porch.
    m.st = green;
    m.box({c, 1.49f, .078f}, {.614f, 1.451f, .069f});
    m.st = white;
    for (float d : {-1.f, 1.f}) {
      sash(c + d * .849f, 1.65f, .101f, .179f, 1.081f, false);
      m.st = white;
      m.box({c + d * .626f, 1.5f, .14f}, {.047f, 1.446f, .066f});
      for (float y : {.636f, 1.59f, 2.477f})
        m.box({c + d * .29f, y, .156f}, {.241f, .383f, .019f});
      m.st = green;
      for (float y : {.636f, 1.59f, 2.477f})
        m.box({c + d * .29f, y, .178f}, {.212f, .355f, .019f});
    }
    m.st = white;
    m.bbox({c - 1.71f, 3.23f, -.07f}, {c + 1.71f, 4.243f, 2.446f});
    m.box({c, 4.264f, 1.241f}, {1.889f, .095f, 1.356f});
    m.st = slate;
    m.box({c, 4.395f, 1.241f}, {1.952f, .049f, 1.418f});
    const vec3 origin{c, 3.322f, 2.464f};
    auto arc = [&](int i) { return origin + vec3{1.158f * cosf(i * PI / 24), .636f * sinf(i * PI / 24), 0}; };
    for (int i = 0; i < 24; ++i) {
      m.st = glass;
      m.quad(origin, arc(i), arc(i + 1), origin);
      m.st = white;
      strut(m, arc(i), arc(i + 1), .048f, .052f);
      if (i % 4 == 0) strut(m, origin, arc(i), .041f, .039f);
    }
    m.st = stone;
    // The garden falls away under the west end of the veranda.
    m.bbox({c - 1.662f, -.72f, 0}, {c + 1.662f, .09f, 2.52f});
    m.bbox({c - 1.46f, -.72f, 2.52f}, {c + 1.46f, -.057f, 3.61f});
    porchSteps(m, base, fine, c, 1.46f, 3.61f, -.057f);
    if (fine) {
      hold(m, {c - 1.662f, -.72f, 0}, {c + 1.662f, .09f, 2.52f}, SF_CONCRETE, false);
      hold(m, {c - 1.46f, -.72f, 2.52f}, {c + 1.46f, -.057f, 3.61f}, SF_CONCRETE, false);
    }
    for (float d : {-1.f, 1.f}) {
      m.st = white;
      for (float dx : {1.529f, 5.527f}) {
        const float x = c + d * dx;
        m.box({x, 1.1f, 2.237f}, {.169f, 1.822f, .165f});
        if (fine) hold(m, {x - .169f, -.72f, 2.073f}, {x + .169f, 2.94f, 2.402f}, SF_WOOD, false);
        for (float y : {.171f, 2.656f, 2.851f})
          m.box({x, y, 2.237f}, {.203f, .067f, .199f});
      }
      const float mid = c + d * 4.686f, x = c + d * 1.201f;
      m.box({mid, .045f, 2.236f}, {3.118f, .765f, .113f});
      m.box({mid, .821f, 2.236f}, {3.122f, .051f, .161f});
      if (!fine) continue;
      hold(m, {mid - 3.118f, -.72f, 2.12f}, {mid + 3.118f, .87f, 2.36f}, SF_WOOD, false);
      // A pair of white garden urns on square pedestals.
      m.box({x, .09f, 3.194f}, {.179f, .81f, .179f});
      for (float y : {.113f, .894f}) m.box({x, y, 3.194f}, {.257f, .077f, .257f});
      m.cyl({x, .965f, 3.194f}, {x, 1.164f, 3.194f}, .211f, .097f, 12);
      m.cyl({x, 1.162f, 3.194f}, {x, 1.49f, 3.194f}, .101f, .382f, 16);
      m.cyl({x, 1.488f, 3.194f}, {x, 1.541f, 3.194f}, .407f, .407f, 16);
      hold(m, {x - .249f, -.72f, 2.939f}, {x + .249f, 1.537f, 3.449f}, SF_CONCRETE, false);
    }
  }
  // Grand Avenue, Idlewyld Inn. Coordinates run along the long wall on
  // the right. The doors sit well back between the two projecting bays.
  void idlewyldFront(MB &m, float w, float H, float base, bool fine) {
    const Finish buff = S(0xc6b384, M_BRICK, .86f, 0, .8f), slate = S(0x504d52, M_ROOF, .87f),
                 grey = S(0x656267, M_WOOD, .75f), cream = S(0xeee2c9, M_WOOD, .74f),
                 pane = S(0x293036, M_METAL, .21f), oak = S(0x503222, M_WOOD, .83f),
                 stone = S(0x9a9085, M_STONE, .85f);
    auto sash = [&](MB &q, float x, float z, float y, float high, float b) {
      q.st = grey;
      q.box({x, y + high * .5f, z}, {b + .081f, high * .5f + .078f, .065f});
      q.box({x, y - .056f, z + .06f}, {b + .158f, .064f, .114f});
      q.st = pane;
      flatWall(q, x - b, x + b, y, y + high, z + .071f);
      q.st = cream;
      q.box({x, y + high * .57f, z + .079f}, {b, .028f, .025f});
      if (fine) for (float d : {-1.f, 1.f})
        q.box({x + d * b, y + high * .5f, z + .08f}, {.024f, high * .5f, .026f});
    };
    auto peak = [&](float x, float z, float back, float b, float y, float rise, Finish fill) {
      ridge(m.X * mYaw(.5f * PI), back, z, -x, b, y, rise, slate, fill, .11f);
      for (float d : {-1.f, 1.f}) {
        m.st = grey;
        strut(m, {x + d * (b + .118f), y - .13f, z + .065f}, {x, y + rise, z + .065f}, .217f, .19f, true);
        m.st = cream;
        strut(m, {x + d * (b + .118f), y - .18f, z + .178f}, {x, y + rise - .05f, z + .178f}, .047f, .047f);
      }
    };
    const float left = -7.1f, door = -3.38f, bay = -1.23f;
    // Roof ridge, gabled dormer, single sash dormer and chimney.
    ridge(m.X, -9.53f, w, -5.29f, 5.52f, H, 3.42f, slate, buff, .113f);
    m.st = cream;
    m.box({1.74f, H, .22f}, {11.38f, .091f, .19f});
    m.box({door, H - .155f, -1.632f}, {1.49f, .15f, 1.745f});
    m.bbox({4.29f, H, -3.08f}, {8.54f, H + 1.91f, .094f});
    peak(6.415f, .19f, -5.28f, 2.18f, H + 1.91f, 1.87f, cream);
    for (int i = -1; i <= 1; ++i) sash(m, 6.415f + 1.29f * i, .171f, H + .31f, 1.39f, .541f);
    m.st = grey;
    m.bbox({door - .67f, H, -3.21f}, {door + .67f, H + 1.92f, -.25f});
    m.box({door, H + 1.96f, -1.76f}, {.786f, .074f, 1.72f});
    sash(m, door, -.18f, H + .18f, 1.57f, .484f);
    m.st = buff;
    m.box({2.46f, H + 1.88f, -2.43f}, {.31f, 1.974f, .527f});
    m.st = stone;
    m.box({2.46f, H + 3.85f, -2.43f}, {.42f, .114f, .633f});
    for (float x : {2.86f, 6.69f, 10.52f}) {
      sash(m, x, .06f, 4.24f, 2.27f, .586f);
      sash(m, x, .06f, 1.18f, 1.99f, .594f);
    }
    // Left bay and the small balcony under the deep bargeboards.
    m.st = buff;
    m.box({left, 3.66f, .037f}, {2.426f, 3.74f, .181f});
    for (float dx : {-1.068f, 1.068f}) {
      sash(m, left + dx, .277f, 4.19f, 2.31f, .568f);
      sash(m, left + dx, .277f, 1.19f, 2.01f, .604f);
    }
    peak(left, .714f, -7.7f, 2.871f, H, 3.83f, grey);
    m.st = pane;
    flatWall(m, left - 1.21f, left + 1.21f, H, H + 1.933f, .729f);
    for (float dx : {-.528f, .528f}) sash(m, left + dx, .774f, H + .26f, 1.546f, .394f);
    m.st = grey;
    m.box({left, H, .563f}, {1.534f, .133f, .622f});
    m.st = cream;
    for (float y : {H + .19f, H + .84f})
      m.box({left, y, 1.09f}, {1.432f, .066f, .091f});
    for (int i = -8; i <= 8; i++) m.box({left + .171f * i, H + .52f, 1.09f}, {.039f, .34f, .052f});
    for (float d : {-1.f, 1.f}) {
      m.box({left + d * 1.364f, H + 1, 1.09f}, {.07f, 1, .071f});
      for (float y : {H + .19f, H + .84f, H + 1.96f})
        m.box({left + d * 1.364f, y, .89f}, {.08f, .061f, .262f});
      if (fine) for (int i = 1; i < 16; ++i) {
        const float u = i / 16.f;
        m.box({left + d * 2.86f * u, H + 3.52f - u * 3.82f, .754f}, {.076f, .079f, .032f});
      }
    }
    // Round oriel with its own conical roof above the veranda.
    auto ring = [&](float a, float b, float r, float t, Finish f) {
      m.st = f;
      m.cyl({bay, a, .641f}, {bay, b, .641f}, r, t, 20);
    };
    ring(3.49f, H, 1.19f, 1.19f, buff);
    ring(H, H + 1.71f, 1.347f, 1.347f, grey);
    ring(H - .22f, H, 1.236f, 1.432f, cream);
    ring(H + 1.61f, H + 1.73f, 1.469f, 1.469f, cream);
    ring(H + 1.73f, H + 3.45f, 1.644f, .051f, slate);
    ring(H + 3.4f, H + 3.81f, .106f, .018f, grey);
    for (int i = -2; i <= 2; i++) {
      const float a = .62832f * i;
      MB q = on(m.X, {bay, 0, .641f}, {sinf(a), 0, cosf(a)});
      if (abs(i) <= 1) sash(q, 0, 1.198f, 4.19f, 2.302f, .329f);
      sash(q, 0, 1.36f, H + .25f, 1.14f, .358f);
    }
    // Porch floor runs into the recessed doorway.
    auto grade = [&](float x, float z) {
      return gTown.lift(xform(m.X, {x, 0, z})) - base;
    };
    const float deck = clampf(grade(door, 1.55f) + .164f, .23f, .98f);
    m.st = stone;
    m.bbox({-5.62f, -.58f, -.14f}, {w, deck, 1.548f});
    m.bbox({-4.71f, -.58f, -3.54f}, {-2.46f, deck, -.14f});
    porchSteps(m, base, fine, door, 1.19f, 1.548f, deck);
    if (fine) {
      hold(m, {-5.62f, -.58f, -.14f}, {w, deck, 1.548f}, SF_CONCRETE, false);
      hold(m, {-4.71f, -.58f, -3.54f}, {-2.46f, deck, -.14f}, SF_CONCRETE, false);
      // Paving across the strip of lawn between the porch and the drive.
      auto path = [&](float dx, float z) {
        return vec3{door + dx, grade(door + dx, z) + .047f, z};
      };
      for (int i = 0; i < 7; ++i) {
        float z = 1.48f + .475f * i;
        m.quad(path(-1.19f, z), path(-1.19f, z + .475f), path(1.19f, z + .475f), path(1.19f, z));
      }
    }
    m.st = oak;
    m.box({door, 1.61f, -3.268f}, {.827f, 1.43f, .127f});
    for (float dx : {-.362f, .362f}) {
      m.st = pane;
      flatWall(m, door + dx - .29f, door + dx + .29f, 1.29f, 2.67f, -3.128f);
      m.st = grey;
      m.box({door + dx, 1.085f, -3.124f}, {.294f, .144f, .036f});
    }
    shopName(m, "36", 0, door, 2.87f, -3.114f, .41f, .186f, 0xe4c280, 0, false);
    m.st = slate;
    m.quad({-5.73f, 3.52f, 1.75f}, {w + .12f, 3.52f, 1.75f}, {w + .12f, 3.89f, -.13f}, {-5.73f, 3.89f, -.13f});
    m.st = grey;
    m.bbox({-5.74f, 3.34f, -.12f}, {w + .12f, 3.528f, 1.77f});
    m.bbox({-4.78f, 3.34f, -3.51f}, {-2.4f, 3.528f, -.119f});
    peak(door, 1.781f, -3.42f, 2.12f, 3.5f, 1.739f, oak);
    m.st = S(0x692935, M_WOOD, .67f);
    m.box({door, 4.11f, 1.806f}, {.8f, .238f, .068f});
    shopName(m, "IDLEWYLD", 0, door, 4.11f, 1.891f, 1.382f, .221f, 0xead3ac, 0, false);
    const float posts[] = {-5.53f, -5.05f, -4.795f, -1.96f, -1.705f, .725f, 3.187f, 5.623f, 8.05f, 10.48f, 12.94f};
    for (float x : posts) {
      m.st = grey;
      m.box({x, 1.78f, 1.424f}, {.076f, 1.59f, .078f});
      if (!fine) continue;
      hold(m, {x - .077f, .19f, 1.35f}, {x + .077f, 3.37f, 1.51f}, SF_WOOD, false);
      m.st = cream;
      for (float y : {deck + .079f, deck + .39f, 2.537f, 2.81f, 3.28f})
        m.box({x, y, 1.424f}, {.102f, .064f, .104f});
    }
    m.st = cream;
    for (float y : {2.87f, 3.316f}) m.box({3.693f, y, 1.456f}, {9.301f, .046f, .085f});
    if (fine) for (int i = 0; i < 100; i++)
      m.box({-5.493f + i * .185f, 3.096f, 1.46f}, {.026f, .218f, .031f});
  }
  // East Lions, park elevation. Narrow folded sheets, interrupted at
  // the full-height slots and at the glazed court between the two halls.
  void eastLionsWall(MB &m, float w, float H, float y, int edge, bool fine) {
    const Finish steel = S(0x38393d, M_METAL, .57f), sill = S(0x5c595b, M_METAL, .6f);
    const bool court = edge >= 12 && edge <= 14;
    const bool tall = edge == 13;
    const float bottom = (court ? (tall ? 8.18f : 8.44f) : edge < 12 ? 1.29f : 2.78f) - y;
    // The supporting wall and its glazing continue behind the screen.
    m.st = steel;
    flatWall(m, 0, w, 0, H, .022f);
    if (bottom > 0) {
      glassWall(m, 0, w, 0, bottom, .17f, 3, -y, court ? 4.13f : 2.79f, 26);
      m.st = steel;
      const int n = std::max(1, (int)roundf(w / 1.58f));
      for (int i = 0; i <= n; i++)
        m.box({w * i / n, bottom * .5f, .193f}, {.038f, bottom * .5f, .056f});
      if (court) m.box({w * .5f, 4.13f - y, .212f}, {w * .5f, .048f, .087f});
    }
    if (w < 1.8f) return;
    const float z = .449f;
    const bool slot = edge >= 3 && edge <= 29 && !court;
    const float gap = slot ? .114f : 0;
    const int n = std::max(1, (int)roundf((w - 2 * gap) / .35f));
    const float step = (w - 2 * gap) / n;
    const unsigned shades[] = {0x928f8e, 0xadaaa8, 0xa8a2a1, 0xb6b2af, 0x848184, 0x9b9692, 0xb9b5b0, 0x777779};
    m.st = sill;
    m.bbox({gap, bottom, -.05f}, {w - gap, H, z - .035f});
    m.box({w * .5f, H, .27f}, {w * .5f - gap, .067f, .26f});
    m.box({w * .5f, bottom, .27f}, {w * .5f - gap, .057f, .26f});
    const int tiers = court ? 1 : 3;
    for (int j = 0; j < tiers; ++j) {
      const float a = lerp(bottom, H, (float)j / tiers) + .023f;
      const float b = lerp(bottom, H, (j + 1.f) / tiers) - .023f;
      for (int i = 0; i < n; ++i) {
        const float x = gap + i * step, end = x + step, fold = x + step * .71f;
        const int k = (i / 3 + i * 5 + edge * 3 + (j == 1 ? i % 2 : 0)) % 8;
        m.st = S(shades[k], M_METAL, .62f);
        if (!fine) flatWall(m, x, end, a, b, z);
        else {
          m.quad({x, a, z}, {fold, a, z + .054f}, {fold, b, z + .054f}, {x, b, z});
          m.quad({fold, a, z + .054f}, {end, a, z}, {end, b, z}, {fold, b, z + .054f});
        }
      }
    }
  }
  // The blue gable at Adelaide and Central, with a smaller gable over
  // the left end of the veranda. The sunbursts sit just above the shutters.
  void catHospital(MB &m, float w, float H, float base, bool fine) {
    const Finish sky = S(0x83a4c5, M_WOOD, .83f), blue = S(0x314d77, M_WOOD, .76f),
                 indigo = S(0x202e4a, M_WOOD, .79f), yellow = S(0xe3bc65, M_WOOD, .78f),
                 red = S(0x8b2530, M_WOOD, .71f), roof = S(0x41444e, M_ROOF, .87f),
                 glass = S(0x283445, M_METAL, .22f), stone = S(0x94847b, M_STONE, .88f);
    const float c = w * .5f;
    m.st = sky;
    flatWall(m, 0, w, -.53f, H);
    ridge(m.X * mYaw(.5f * PI), -12.54f, 0, -c, c, H, 3.69f, roof, sky, .26f);
    m.st = blue;
    flatWall(m, 0, w, -.54f, 3.41f, .018f);
    if (fine) {
      for (int i = 0; i < 57; ++i) {
        const float y = .21f + .175f * i;
        const float half = c * std::min(1.f, (H + 3.69f - y) / 3.69f);
        m.st = y < 3.4f ? blue : sky;
        m.box({c, y, y < 3.4f ? .029f : .012f}, {half, .012f, .017f});
      }
    }
    auto gable = [&](float x, float y, float z, float b, float h) {
      for (float d : {-1.f, 1.f}) {
        m.st = indigo;
        strut(m, {x + d * b, y, z}, {x, y + h, z}, .44f, .21f, true);
        m.st = yellow;
        strut(m, {x + d * b, y - .077f, z + .19f}, {x, y + h - .077f, z + .19f}, .091f, .112f, true);
      }
    };
    gable(c, H - .22f, .18f, c + .26f, 3.91f);
    m.st = indigo;
    m.box({c, 6.63f, .065f}, {c, .242f, .074f});
    for (int i = 0; i < 17; i++) {
      const float x = (i + .5f) * w / 17;
      m.st = yellow;
      m.box({x, 6.63f, .151f}, {.219f, .171f, .021f});
      if (!fine) continue;
      m.st = S(0xae7434, M_WOOD, .85f);
      for (int j = 0; j < 4; j++) {
        const vec3 u{.132f * cosf(j * PI * .25f), .132f * sinf(j * PI * .25f), 0}, p{x, 6.63f, .18f};
        strut(m, p - u, p + u, .018f, .027f, true);
      }
    }
    auto sash = [&](float x, float y, float b, float h, bool shutters) {
      m.st = yellow;
      m.box({x, y, .067f}, {b + .135f, h + .111f, .085f});
      m.box({x, y - h - .09f, .13f}, {b + .18f, .061f, .105f});
      m.st = glass;
      flatWall(m, x - b, x + b, y - h, y + h, .164f);
      m.st = yellow;
      m.box({x, y, .18f}, {b, .025f, .027f});
      m.box({x, y, .18f}, {.02f, h, .027f});
      if (!shutters) return;
      for (float d : {-1.f, 1.f}) {
        const float a = x + d * (b + .37f);
        m.st = blue;
        m.box({a, y, .065f}, {.226f, h + .094f, .065f});
        if (fine) for (int j = -8; j <= 8; j++)
          m.box({a, y + j * .1f, .134f}, {.193f, .024f, .024f});
      }
    };
    sash(c, 7.95f, .346f, .45f, false);
    for (float x : {2.18f, w - 2.18f}) sash(x, 5.24f, .562f, .879f, true);
    for (float x : {4.97f, 6.23f}) sash(x, 1.95f, .507f, .81f, false);
    m.st = indigo;
    m.box({1.96f, 1.63f, .092f}, {.855f, 1.31f, .083f});
    m.st = red;
    m.box({1.96f, 1.52f, .186f}, {.666f, 1.17f, .035f});
    m.st = glass;
    flatWall(m, 1.48f, 2.44f, 1.53f, 2.54f, .23f);
    m.st = yellow;
    m.box({2.49f, 1.39f, .26f}, {.039f, .101f, .045f});
    shopName(m, "596", 0, 1.96f, 2.808f, .204f, .55f, .157f, 0xe6c887, 0, false);
    m.st = stone;
    m.bbox({0, -.5f, 0}, {w, .36f, 1.98f});
    m.bbox({.85f, -.5f, 1.98f}, {3.07f, .18f, 2.36f});
    porchSteps(m, base, fine, 1.96f, 1.11f, 2.36f, .18f);
    if (fine) {
      hold(m, {0, -.5f, 0}, {w, .36f, 1.98f}, SF_CONCRETE, false);
      hold(m, {.85f, -.5f, 1.98f}, {3.07f, .18f, 2.36f}, SF_CONCRETE, false);
      auto path = [&](float x, int i) {
        const float z = 2.25f + i * .69f;
        return vec3{x, gTown.lift(xform(m.X, {x, 0, z})) - base + .033f, z};
      };
      for (int i = 0; i < 5; ++i)
        m.quad(path(.85f, i), path(.85f, i + 1), path(3.07f, i + 1), path(3.07f, i));
    }
    m.st = roof;
    strut(m, {c, 3.94f, -.02f}, {c, 3.29f, 2.19f}, w + .41f, .156f, true);
    ridge(m.X * mYaw(.5f * PI), .07f, 2.23f, -1.96f, 1.68f, 3.33f, 1.14f, roof, sky, .094f);
    gable(1.96f, 3.274f, 2.25f, 1.76f, 1.196f);
    m.st = indigo;
    m.box({c, 3.17f, 1.96f}, {c + .182f, .165f, .255f});
    for (float x : {.22f, 3.67f, 7.54f}) {
      m.st = yellow;
      m.box({x, 1.69f, 1.85f}, {.102f, 1.36f, .102f});
      if (fine) hold(m, {x - .11f, .36f, 1.74f}, {x + .11f, 3.04f, 1.96f}, SF_WOOD, false);
      m.st = red;
      m.box({x, 2.78f, 1.85f}, {.139f, .307f, .139f});
      m.st = indigo;
      for (float y : {.48f, 1.29f, 2.16f, 3.f}) m.box({x, y, 1.85f}, {.145f, .065f, .145f});
    }
    m.st = S(0xf1e7d6, M_PLAIN, .82f);
    m.box({5.605f, 2.722f, 1.87f}, {1.8f, .34f, .083f});
    shopName(m, "Central", 10, 5.605f, 2.866f, 1.972f, 2.24f, .234f, 0x81212c, 0, false);
    shopName(m, "Cat Hospital", 10, 5.605f, 2.572f, 1.972f, 3.199f, .248f, 0x81212c, 0, false);
    if (!fine) return;
    Rng rng(596);
    for (int i = 0; i < 18; i++) {
      const float x = 3.64f + .25f * i, z = rng.r(2.34f, 3.22f);
      leaves(m, {x, gTown.lift(xform(m.X, {x, 0, z})) - base, z}, rng.r(.45f, .95f), false, rng);
    }
  }
  // McIntosh Gallery. The entrance faces University College across the lawn.
  void mcintoshWall(MB &m, float w, float H, float base, bool entry, bool fine) {
    const Finish stone = S(0x998f7d, M_STONE, .91f), trim = S(0xc4b69e, M_STONE, .85f),
                 black = S(0x252423, M_METAL, .48f), red = S(0xad1720, M_PLAIN, .68f);
    m.st = stone;
    flatWall(m, 0, w, -.85f, H);
    if (!entry) {
      if (w < 5) return;
      const int count = std::max(2, (int)roundf(w / 3.21f));
      for (int i = 0; i < count; ++i) {
        const float x = w * (i + .5f) / count;
        for (float y : {.19f, 2.82f}) {
          const float h = y < 1 ? .78f : 1.48f;
          m.st = trim;
          m.box({x, y + h * .5f, .014f}, {.64f, h * .5f + .14f, .08f});
          m.box({x, y - .045f, .09f}, {.72f, .076f, .104f});
          m.st = black;
          flatWall(m, x - .545f, x + .545f, y, y + h, .104f);
          if (!fine) continue;
          m.st = trim;
          for (int j = -1; j <= 1; j++)
            m.box({x + .273f * j, y + h * .5f, .127f}, {j ? .014f : .033f, h * .5f, .017f});
          for (int j = 1; j < (y < 1 ? 3 : 5); j++)
            m.box({x, y + h * j / (y < 1 ? 3 : 5), .129f}, {.55f, .016f, .018f});
        }
      }
      return;
    }
    m.X = m.X * mTrans({w * .5f, 0, 0});
    m.st = red;
    m.box({0, 2.31f, .051f}, {.886f, 1.223f, .079f});
    for (float d : {-1.f, 1.f}) {
      m.st = trim;
      m.box({d * 1.05f, 2.37f, .137f}, {.202f, 1.31f, .162f});
      for (float y : {1.18f, 3.55f})
        m.box({d * 1.05f, y, .19f}, {.26f, .103f, .173f});
      if (!fine) continue;
      m.st = stone;
      for (int i = -2; i <= 2; ++i)
        m.box({d * 1.05f + .06f * i, 2.36f, .301f}, {.013f, 1.06f, .012f});
      for (int i = 0; i < 3; ++i) {
        const float y = 1.53f + i * .786f;
        m.st = S(0x73131a, M_PLAIN, .78f);
        m.box({d * .435f, y, .133f}, {.333f, .31f, .012f});
        m.st = red;
        m.box({d * .435f, y, .15f}, {.299f, .277f, .015f});
      }
      m.st = black;
      m.box({d * .074f, 2.11f, .212f}, {.025f, .189f, .048f});
      // A bracket lantern on either side of the doorway.
      const float x = d * 1.55f;
      m.box({x, 3.29f, .21f}, {.032f, .035f, .224f});
      m.box({x, 3.02f, .38f}, {.14f, .245f, .129f});
      m.cyl({x, 3.26f, .38f}, {x, 3.42f, .38f}, .215f, .024f, 4);
      m.st = S(0xbda584, M_METAL, .38f);
      flatWall(m, x - .108f, x + .108f, 2.82f, 3.20f, .514f);
    }
    m.st = black;
    flatWall(m, -.014f, .014f, 1.09f, 3.53f, .174f);
    m.st = trim;
    m.box({0, 3.78f, .194f}, {1.37f, .19f, .221f});
    m.box({0, 3.98f, .205f}, {1.5f, .061f, .286f});
    m.quad({-1.5f, 4, .37f}, {1.5f, 4, .37f}, {0, 4.92f, .37f}, {0, 4.92f, .37f});
    for (float d : {-1.f, 1.f})
      strut(m, {d * 1.61f, 3.98f, .26f}, {0, 4.94f, .26f}, .55f, .166f, true);
    m.st = stone;
    m.cyl({0, 4.33f, .36f}, {0, 4.33f, .45f}, .237f, .217f, 12);
    m.st = trim;
    // The lawn falls away below the gallery. Divide the full rise to the path.
    const float foot = std::min(gTown.lift(xform(m.X, {-1.41f, 0, 2.99f})),
                                gTown.lift(xform(m.X, {1.41f, 0, 2.99f}))) - base;
    const int steps = std::max(7, (int)ceilf((1.1f - foot) / .18f));
    const float rise = (1.1f - foot) / steps, run = 2.1f / steps;
    for (int i = 0; i < steps; ++i) {
      const vec3 a{-1.41f, std::min(-.59f, foot - .36f), i ? .59f + i * run : 0},
                 b{1.41f, 1.1f - rise * i, .59f + (i + 1) * run};
      m.bbox(a, b);
      if (fine) hold(m, a, b, SF_CONCRETE, false);
    }
    if (!fine) return;
    for (float d : {-1.f, 1.f}) {
      const float x = 1.42f * d;
      m.st = stone;
      auto top = [&](float z) { return lerp(1.49f, foot + .24f, (z - .18f) / 2.64f); };
      strut(m, {x, top(.18f), .18f}, {x, top(2.82f), 2.82f}, .29f, .24f, true);
      for (int i = 0; i < 8; ++i) {
        const float z = .18f + i * .346f;
        m.bbox({x - .127f, -.59f, z - .178f}, {x + .127f, top(z), z + .178f});
      }
      m.st = black;
      for (float z : {.77f, 2.43f})
        m.box({x, top(z) + .4f, z}, {.024f, .4f, .024f});
      strut(m, {x, top(.38f) + .8f, .38f}, {x, top(2.73f) + .8f, 2.73f}, .058f, .058f, true);
    }
    auto path = [&](int i, float d) {
      const float t = i / 12.f, x = -4.65f * t * t + d * 1.39f, z = 2.62f + 9.4f * t;
      return vec3{x, gTown.lift(xform(m.X, {x, 0, z})) - base + .036f, z};
    };
    m.st = S(0xad9e88, M_STONE, .95f);
    for (int i = 0; i < 12; ++i) {
      m.quad(path(i, -1), path(i + 1, -1), path(i + 1, 1), path(i, 1));
      for (float d : {-1.f, 1.f})
        strut(m, path(i, d), path(i + 1, d), .148f, .162f, true);
    }
  }
  // Grosvenor Lodge, Western Road. The two projecting bays have stepped
  // shoulders and a pitched crown. A single veranda joins them at the foot.
  void grosvenorFront(MB &m, float w, float H, float base, bool fine) {
    const Finish buff = S(0xbfa883, M_BRICK, .87f, 0, .8f), stone = S(0x857766, M_STONE, .83f),
                 white = S(0xf1eee1, M_WOOD, .7f), slate = S(0x454650, M_ROOF, .86f),
                 oak = S(0x38291f, M_WOOD, .8f), pane = S(0x202a30, M_METAL, .2f);
    m.st = buff;
    flatWall(m, 0, w, -.8f, H);
    // The long slate roof is visible between the gables.
    ridge(m.X, .26f, w - .26f, -4.92f, 4.93f, H, 3.03f, slate, buff, .11f);
    m.st = stone;
    m.box({w * .5f, H - .07f, .048f}, {w * .5f, .078f, .127f});
    // Sash windows, with stone surrounds upstairs.
    auto sash = [&](float x, float b, float lo, float hi, float z, int lights) {
      m.st = lo > 3 ? stone : white;
      m.box({x, (lo + hi) * .5f, z}, {b + .128f, (hi - lo) * .5f + .119f, .08f});
      for (float y : {lo, hi}) m.box({x, y, z + .067f}, {b + .19f, .073f, .117f});
      if (lo > 3 && fine)
        for (float d : {-1.f, 1.f}) m.box({x + d * (b + .138f), hi - .165f, z + .086f}, {.053f, .17f, .084f});
      m.st = pane;
      flatWall(m, x - b, x + b, lo, hi, z + .088f);
      m.st = white;
      for (int j = 0; j <= lights; j++)
        m.box({lerp(x - b, x + b, (float)j / lights), (hi + lo) * .5f, z + .11f},
              {lights == 3 ? .048f : .033f, (hi - lo) * .5f, .035f});
      for (int i = 0; i <= 3; i++)
        m.box({x, lerp(lo, hi, i / 3.f), z + .112f}, {b, .025f, .036f});
    };
    for (float c : {5.04f, 15.64f}) {
      const float a = 3.48f, b = 2.63f, shoulder = H + .77f, y = H + 1.51f;
      m.st = buff;
      m.bbox({c - a, .28f, -.04f}, {c + a, shoulder, .63f});
      m.bbox({c - b, shoulder, -.065f}, {c + b, y, .63f});
      ridge(m.X * mYaw(.5f * PI), -6.6f, .59f, -c, 1.84f, y, 1.99f, slate, buff, .043f);
      // Pitched slate runs into the main roof behind the masonry.
      ridge(m.X * mYaw(.5f * PI), -6.5f, .21f, -c, 3.37f, H, 3.05f, slate, buff, .04f);
      m.st = stone;
      for (float d : {-1.f, 1.f}) {
        m.box({c + d * (a + b) * .5f, shoulder, .32f}, {(a - b) * .5f + .06f, .073f, .407f});
        m.box({c + d * b, (y + shoulder) * .5f, .66f}, {.06f, .454f, .082f});
        m.box({c + d * (b + 1.84f) * .5f, y, .32f}, {(b - 1.84f) * .5f + .07f, .075f, .407f});
        strut(m, {c + 1.86f * d, y, .61f}, {c, y + 2.01f, .61f}, .23f, .16f, true);
        if (fine) for (int i = 0; i < 9; i++)
          m.box({c + d * (a - .119f), 3.96f + i * .335f, .643f}, {i % 2 ? .12f : .195f, .162f, .038f});
      }
      m.box({c, 8.12f, .657f}, {.59f, .51f, .101f});
      m.cyl({c, y + 1.28f, .68f}, {c, y + 2.94f, .68f}, .124f, .064f, 9);
      if (fine) {
        for (float u : {2.16f, 2.29f, 2.9f})
          m.cyl({c, y + u, .68f}, {c, y + u + .072f, .68f}, .129f, .127f, 9);
        m.st = oak;
        flatWall(m, c - .47f, c + .47f, 7.74f, 8.5f, .763f);
        m.st = stone;
        for (int i = -2; i <= 2; i++)
          m.box({c + .16f * i, 8.12f, .777f}, {.022f, .38f, .026f});
      }
      sash(c, .706f, 4.13f, 6.13f, .68f, 2);
      sash(c, 1.44f, .72f, 2.75f, .68f, 3);
    }
    const float door = 10.31f;
    sash(door, .46f, 4.17f, 6.17f, .062f, 1);
    m.st = oak;
    m.box({door, 1.57f, .066f}, {1.04f, 1.38f, .094f});
    m.st = pane;
    for (float dx : {-.42f, .42f}) flatWall(m, door + dx - .337f, door + dx + .337f, 1.23f, 2.58f, .173f);
    m.st = stone;
    m.bbox({-2.61f, -.68f, -.04f}, {w, .32f, 2.74f});
    m.bbox({8.86f, -.5f, 2.74f}, {11.76f, .16f, 3.17f});
    porchSteps(m, base, fine, door, 1.45f, 3.17f, .16f);
    if (fine) {
      hold(m, {-2.61f, -.68f, 0}, {w, .32f, 2.74f}, SF_CONCRETE, false);
      hold(m, {8.86f, -.5f, 2.74f}, {11.76f, .16f, 3.17f}, SF_CONCRETE, false);
    }
    m.st = slate;
    m.quad({-2.73f, 3.18f, 2.89f}, {w + .15f, 3.18f, 2.89f}, {w + .15f, 3.81f, -.02f}, {-2.73f, 3.81f, -.02f});
    m.st = white;
    m.bbox({-2.73f, 3.00f, -.02f}, {w + .15f, 3.18f, 2.89f});
    for (float x : {-2.72f, w + .14f}) {
      const vec3 a{x, 3.17f, 2.89f}, b{x, 3.17f, -.02f}, c{x, 3.81f, -.02f};
      m.quad(a, b, c, c);
      m.quad(b, a, c, c);
    }
    const float post[] = {-2.46f, 0, 2.31f, 4.87f, 7.43f, 8.9f, 11.72f, 13.35f, 15.68f, 18.05f, 20.16f};
    Rng rng(1853);
    for (int i = 0; i <= 10; i++) {
      const float x = post[i];
      m.st = white;
      m.cyl({x, .31f, 2.51f}, {x, 3.04f, 2.51f}, .087f, .077f, 8);
      if (fine) {
        hold(m, {x - .083f, .32f, 2.43f}, {x + .083f, 3, 2.59f}, SF_WOOD, false);
        for (float y : {.44f, 1.09f, 2.45f, 2.58f, 2.93f})
          m.box({x, y, 2.51f}, {.129f, .05f, .129f});
        for (float d : {-1.f, 1.f}) {
          if ((!i && d < 0) || (i == 10 && d > 0)) continue;
          strut(m, {x, 2.53f, 2.51f}, {x + .36f * d, 2.83f, 2.51f}, .083f, .086f);
          strut(m, {x + .34f * d, 2.82f, 2.51f}, {x + .89f * d, 3.02f, 2.51f}, .083f, .086f);
        }
      }
      if (i == 10 || i == 5) continue;
      const float next = post[i + 1];
      for (float y : {.46f, 1.09f}) m.box({(x + next) * .5f, y, 2.51f}, {(next - x) * .5f, .048f, .091f});
      if (!fine) continue;
      hold(m, {x, .33f, 2.45f}, {next, 1.14f, 2.57f}, SF_WOOD, false);
      for (int j = 0; j < 3; j++) {
        const float a = lerp(x, next, j / 3.f), b = lerp(x, next, (j + 1) / 3.f);
        strut(m, {a, .46f, 2.51f}, {b, 1.09f, 2.51f}, .049f, .057f);
        strut(m, {a, 1.09f, 2.51f}, {b, .46f, 2.51f}, .049f, .057f);
      }
      for (float xx = x + .17f; xx < next; xx += .39f) {
        const float z = rng.r(3.f, 3.52f);
        leaves(m, {xx, gTown.lift(xform(m.X, {xx, 0, z})) - base, z}, rng.r(.42f, .89f), true, rng);
      }
    }
  }
  // 757 Richmond. The projecting window is clad in narrow vertical boards.
  // The shop door is to its right under a separate little canopy.
  void clippersFront(MB &m, float w, float H, float base, bool fine) {
    const Finish brick = S(0xd9cebb, M_BRICK, .91f, 0, .75f), dark = S(0x292727, M_METAL, .52f),
                 boards = S(0x404248, M_PLAIN, .78f), pale = S(0xede6d7, M_PLAIN, .77f),
                 roof = S(0x39383b, M_ROOF, .81f), stone = S(0xc6baac, M_STONE, .86f);
    m.st = brick;
    flatWall(m, 0, w, -.76f, H);
    ridge(m.X * mYaw(.5f * PI), -6.6f, .12f, -1.83f, 1.94f, H, 2.04f, roof, boards, .14f);
    m.st = dark;
    m.box({w * .5f, H, .093f}, {w * .5f + .12f, .085f, .14f});
    auto frame = [&](float a, float b, float low, float high, float z, int n, float bar) {
      m.st = dark;
      for (int i = 0; i <= n; i++)
        m.box({lerp(a, b, (float)i / n), (high + low) * .5f, z}, {.029f, (high - low) * .5f, .038f});
      for (float y : {low, bar, high}) m.box({(a + b) * .5f, y, z}, {(b - a) * .5f + .038f, .034f, .04f});
    };
    for (auto x : {.55f, 4.21f, 1.27f}) {
      const bool attic = x == 1.27f;
      const float b = attic ? 2.36f : x < 1 ? 3.12f : 4.94f;
      const float low = attic ? H + .32f : 4.01f, high = attic ? H + 1.04f : 6.21f;
      const float z = attic ? .153f : .042f;
      glassWall(m, x, b, low, high, z, 3, low, high - low, 8);
      frame(x, b, low, high, z + .03f, x < 1 ? 5 : attic ? 2 : 1, high - (attic ? .28f : .62f));
    }
    m.st = boards;
    m.bbox({.13f, -.56f, -.015f}, {3.53f, 3.78f, .78f});
    if (fine) hold(m, {.13f, -.56f, 0}, {3.53f, 3.78f, .78f}, SF_WOOD, false);
    m.st = pale;
    for (float x : {.15f, 3.51f, .6f, 3.06f})
      m.box({x, 1.95f, .804f}, {.031f, 1.83f, .038f});
    for (float y : {.16f, .76f, 3.13f, 3.77f})
      m.box({1.83f, y, .809f}, {1.72f, .037f, .053f});
    // Use the barber interior on both sides of the jamb.
    auto pane = [&](float a, float b, float low, float high, float z) {
      const float u = 12 * 25.2f + 7.4f;
      m.st = S(0xffffff, M_SHOPWIN, .1f);
      m.quadUV({a, low, z}, {b, low, z}, {b, high, z}, {a, high, z},
               {u + a, low - .28f, u + b, high - .28f});
    };
    pane(.66f, 3.f, .83f, 3.08f, .812f);
    frame(.66f, 3.f, .83f, 3.08f, .843f, 4, 2.57f);
    m.st = dark;
    for (float y : {1.37f, 1.97f})
      m.box({1.83f, y, .844f}, {1.17f, .012f, .025f});
    m.box({4.57f, 3.64f, .41f}, {.92f, .113f, .57f});
    m.box({4.57f, 1.85f, .04f}, {.623f, 1.35f, .063f});
    pane(4.04f, 5.1f, .73f, 3.1f, .115f);
    frame(4.04f, 5.1f, .73f, 3.1f, .154f, 1, 2.53f);
    m.box({4.92f, 1.43f, .222f}, {.027f, .19f, .052f});
    if (!fine) return;
    m.st = stone;
    for (int i = 0; i < 2; ++i) {
      const vec3 a{3.55f, -.58f, i * .59f}, b{w, .54f - .16f * i, (i + 1) * .59f};
      m.bbox(a, b);
      hold(m, a, b, SF_CONCRETE, false);
    }
    porchSteps(m, base, fine, (3.55f + w) * .5f, (w - 3.55f) * .5f, 1.18f, .38f);
    m.st = S(0x303236, M_PLAIN, .83f);
    for (int i = 1; i < 25; ++i)
      m.box({.13f + .136f * i, 1.96f, .787f}, {.007f, 1.81f, .008f});
    m.st = stone;
    const auto point = [&](float x, int j) {
      const float z = lerp(1.57f, 6.26f, (float)j / 5);
      return vec3{x, gTown.lift(xform(m.X, {x, 0, z})) - base + .04f, z};
    };
    const float edge[] = {0, 1.18f, 2.36f, 3.55f, w};
    Rng rng(757);
    for (int i = 0; i < 4; ++i) {
      const float a = edge[i], b = edge[i + 1];
      for (int j = 0; j < 5; ++j)
        m.quad(point(a, j), point(a, j + 1), point(b, j + 1), point(b, j));
      if (i == 3) {
        // Take the path under the tread even where the turf rises at the door.
        auto toe = [&](float x) {
          return vec3{x, gTown.lift(xform(m.X, {x, 0, 1.12f})) - base + .04f, 1.12f};
        };
        m.quad(toe(a), point(a, 0), point(b, 0), toe(b));
      } else {
        for (float x : {a + .22f, a + .58f, a + .98f})
          leaves(m, {x, gTown.lift(xform(m.X, {x, 0, 1.19f})) - base, 1.19f}, rng.r(.39f, .51f), false, rng);
      }
    }
    shopName(m, "757", 0, 5.394f, 1.88f, .034f, .283f, .11f, 0x292729, 0, false);
    // Barber pole with helical bands and a small globe.
    const vec3 pole{.386f, 2.05f, .994f};
    auto stripe = [&](int i, int j) {
      const float a = TAU * (i / 16.f - j / 16.f);
      return pole + vec3{.074f * sinf(a), j * .0255f, .074f * cosf(a)};
    };
    for (int j = 0; j < 32; ++j)
      for (int i = 0; i < 16; ++i) {
        m.st = (i / 4) % 2 ? pale : S(i < 8 ? 0x344c70 : 0x99392c, M_PLAIN, .51f);
        m.quad(stripe(i, j), stripe(i + 1, j), stripe(i + 1, j + 1), stripe(i, j + 1));
      }
    m.st = dark;
    for (float y : {2.04f, 2.87f}) {
      m.box({pole.x, y, .89f}, {.047f, .03f, .1f});
      m.cyl({pole.x, y - .04f, pole.z}, {pole.x, y + .04f, pole.z}, .094f, .094f, 12);
    }
    m.st = pale;
    for (int i = 0; i < 6; ++i) {
      const float a = PI * i / 6, b = PI * (i + 1) / 6;
      m.cyl({pole.x, 2.977f - .077f * cosf(a), pole.z}, {pole.x, 2.977f - .077f * cosf(b), pole.z},
            .078f * fabsf(sinf(a)), .078f * fabsf(sinf(b)), 12);
    }
  }
  // Savoy Street. Both sectional doors sit behind a continuous sunshade.
  void savoyHall(MB &m, float w, float H, float base, bool fine) {
    const Finish frame = S(0xb4b7b5, M_METAL, .43f), steel = S(0x485057, M_METAL, .51f);
    m.st = S(0xc8c3b8, M_STONE, .81f);
    flatWall(m, 0, w, -.6f, H);
    const float c = w * .5f;
    m.bbox({.4f, -.38f, 0}, {w - .4f, H, .55f});
    glassWall(m, .48f, w - .48f, .02f, H, .57f, 1, 0, H, 11);
    m.st = steel;
    for (float dx : {-5.f, -4.45f, -.55f, .55f, 4.45f, 5.f})
      m.box({c + dx, H * .5f, .605f}, {.055f, H * .5f, .053f});
    m.box({c, H - .13f, .46f}, {c - .27f, .13f, .35f});
    for (int i = 0; i < 5; ++i) {
      m.st = i == 0 ? steel : frame;
      m.box({c, 4.48f + .307f * i, .756f}, {c - .37f, .034f, .153f});
    }
    m.st = frame;
    for (float x : {c - 2.45f, c + 2.45f}) {
      for (int i = -2; i <= 2; ++i)
        m.box({x + .953f * i, 2.24f, .619f}, {.035f, 2.24f, .042f});
      for (int j = 0; j <= 7; ++j)
        m.box({x, j * .62f + .084f, .626f}, {1.93f, .046f, .047f});
    }
    if (!fine) return;
    // The entrance walk and asphalt run out to the sidewalk on Savoy.
    auto surface = [&](float a, float b, float start, float end, int nx, int nz) {
      const auto at = [&](int i, int j) {
        const float x = lerp(a, b, (float)i / nx), z = lerp(start, end, (float)j / nz);
        return vec3{x, gTown.lift(xform(m.X, {x, 0, z})) - base + .048f, z};
      };
      for (int i = 0; i < nx; ++i)
        for (int j = 0; j < nz; ++j)
          m.quad(at(i, j), at(i, j + 1), at(i + 1, j + 1), at(i + 1, j));
    };
    m.st = S(0x555358, M_ASPHALT, .92f);
    surface(0, w + .72f, .15f, 34.55f, 7, 22);
    m.st = S(0xbcb9b2, M_STONE, .88f);
    surface(-8.1f, 0, 1.19f, 12.66f, 5, 8);
    surface(-2.13f, 0, 12.66f, 34.55f, 1, 14);
    m.st = steel;
    for (float z : {3.16f, 4.93f, 6.7f, 8.47f}) {
      const vec3 p{-2.34f, gTown.lift(xform(m.X, {-2.34f, 0, z})) - base, z};
      m.cyl(p, p + vec3{0, .99f, 0}, .076f, .076f, 10);
      const vec3 q = xform(m.X, p);
      solid(SOL_CYL, {q.x, 0, q.z}, {.085f, 0, .085f}, 0, q.y, q.y + .99f, q.y + .99f, SF_METAL, true);
    }
  }
  void savoyWing(MB &m, float w, float H, bool left, bool fine) {
    const Finish trim = S(0xbec2bd, M_METAL, .51f);
    m.st = S(0xc9c2b5, M_BRICK, .89f, 0, 1);
    flatWall(m, 0, w, -.55f, H);
    auto window = [&](float a, float b, int n, bool door) {
      const float y = door ? .03f : .16f;
      libraryPane(m, a, b, y, H - .12f, .058f, (a + b) * .5f, 0);
      m.st = trim;
      for (int i = 0; i <= n; ++i)
        m.box({lerp(a, b, (float)i / n), H * .5f, .091f}, {.038f, H * .5f, .044f});
      for (float h : {y, 2.36f, H - .11f})
        m.box({(a + b) * .5f, h, .098f}, {(b - a) * .5f, .048f, .043f});
      if (!door) {
        m.st = S(0x95acaa, M_METAL, .48f);
        m.box({(a + b) * .5f, .42f, .072f}, {.5f * (b - a), .34f, .016f});
      }
    };
    if (left) {
      window(.48f, 4.07f, 4, false);
      window(w - 1.88f, w - .22f, 2, true);
      m.st = S(0x824223, M_WOOD, .76f);
      m.bbox({4.1f, -.28f, .094f}, {w - 1.92f, H, .19f});
      if (!fine) return;
      m.st = S(0x492b20, M_WOOD, .8f);
      for (int i = 1; i < 21; ++i)
        m.box({w * .5f + 1.09f, i * .16f, .194f}, {(w - 6.02f) * .5f, .006f, .006f});
      m.st = trim;
      m.box({w - 1.16f, 1.1f, .19f}, {.024f, .23f, .059f});
    } else window(w - 3.06f, w - .68f, 3, false);
  }
  // The Bungalow, Waterloo Street. The cedar screen around the patio
  // stops at the stairs. The dining room is one short flight above grade.
  void bungalowWall(MB &m, float w, float H, float base, int edge, bool fine) {
    const Finish cedar = S(0x975933, M_WOOD, .77f), stain = S(0x502f21, M_WOOD, .78f),
                 iron = S(0x302928, M_METAL, .56f), slate = S(0x343943, M_ROOF, .89f);
    const float eave = 3.65f, deck = .68f;
    m.st = cedar;
    flatWall(m, 0, w, -.48f, H);
    m.st = S(0x746153, M_STONE, .85f);
    flatWall(m, 0, w, -.51f, 1.28f, .018f);
    m.st = stain;
    m.bbox({-.68f, eave - .16f, -.02f}, {w + .68f, eave, .68f});
    // Fold each course around the hip. The roof projects above the door.
    auto slope = [&](float a, float b, float reach) {
      const int n = fine ? 8 : 1;
      for (int i = 0; i < n; ++i) {
        const float l = (float)i / n, u = (i + 1.f) / n;
        const auto p = [&](float x, float side, float f) {
          const float z = .68f * (1 - f) + .04f;
          return vec3{x + side * z, lerp(eave, H + .08f, f), z + reach};
        };
        m.st = slate;
        const vec3 A = p(a, -1, l), B = p(b, 1, l);
        m.quad(A, B, p(b, 1, u), p(a, -1, u));
        if (fine) {
          m.st = S(0x20232a, M_METAL, .77f);
          m.quad(A, B, B + vec3{0, .025f, .033f}, A + vec3{0, .025f, .033f});
        }
      }
    };
    slope(0, w, 0);
    m.st = iron;
    m.box({w * .5f, H + .075f, .023f}, {w * .5f + .064f, .079f, .064f});
    if (edge != 3 && edge != 0) return;
    const auto panes = [&](float a, float b, float y, int count) {
      const float u = (56 + 6) * 25.2f + 3.f;
      m.st = S(0xffffff, M_SHOPWIN, .1f);
      m.quadUV({a, y, .064f}, {b, y, .064f}, {b, 3.24f, .064f}, {a, 3.24f, .064f},
               {u + a, y - deck, u + b, 3.24f - deck});
      m.st = stain;
      for (int i = 0; i <= count; ++i)
        m.box({lerp(a, b, (float)i / count), (3.24f + y) * .5f, .093f}, {.042f, (3.32f - y) * .5f, .053f});
      for (float t : {y, 3.24f}) m.box({(a + b) * .5f, t, .103f}, {(b - a) * .5f, .062f, .083f});
      if (fine && count > 1) {
        m.st = S(0x855637, M_WOOD, .72f);
        for (int j = 0; j < 16; ++j)
          m.box({(a + b) * .5f, 1.43f + j * .112f, .076f}, {(b - a) * .5f, .009f, .007f});
      }
    };
    if (edge == 0) {
      panes(1.4f, w - 2.1f, 1.35f, 8);
      return;
    }
    const float c = 5.4f;
    panes(.82f, 3.45f, 1.35f, 3);
    panes(c - .59f, c + .59f, deck, 1);
    panes(6.24f, w - 1.38f, 1.35f, 10);
    slope(c - 1.06f, c + 1.06f, .91f);
    m.st = stain;
    m.box({c, 3.56f, 1.09f}, {1.76f, .091f, .54f});
    for (float s : {-1.f, 1.f}) {
      const float x = c + 1.1f * s;
      m.st = slate;
      m.quad({x + .68f * s, eave, .69f}, {x + .68f * s, eave, 1.63f}, {x, H + .08f, .95f}, {x, H + .08f, .03f});
    }
    auto block = [&](vec3 lo, vec3 hi, Finish f) {
      m.st = f;
      m.bbox(lo, hi);
      if (fine) hold(m, lo, hi, SF_WOOD, false);
    };
    block({.12f, -.46f, .02f}, {w - .12f, deck, 3.4f}, stain);
    for (int i = 0; i < 9; ++i) {  // down to the walk, which lies lower than the house: three of them ended knee high above it
      const float z = 3.4f + .34f * i, top = deck - .17f * (i + 1);
      block({c - 1.05f, std::min(-.38f, top - .4f), z}, {c + 1.05f, top, z + .34f}, cedar);
      if (i > 1 && top < gTown.lift(xform(m.X, {c, 0, z + .7f})) - base + .19f) break;
    }
    Rng rng(910);
    for (float s : {-1.f, 1.f}) {
      const float a = s < 0 ? .12f : c + 1.05f, b = s < 0 ? c - 1.05f : w - .12f;
      block({a, -.36f, 3.22f}, {b, 1.65f, 3.42f}, cedar);
      const float x = s < 0 ? a : b - .17f;
      block({x, -.37f, 0}, {x + .17f, 1.65f, 3.24f}, cedar);
      m.st = stain;
      m.box({(a + b) * .5f, 1.66f, 3.3f}, {(b - a) * .5f, .047f, .144f});
      if (!fine) continue;
      for (int i = 1; i < 9; ++i)
        m.box({(a + b) * .5f, .18f * i, 3.43f}, {(b - a) * .5f, .011f, .018f});
      const float railX = c + s;
      m.st = iron;
      for (int i = 0; i <= 5; ++i)
        m.box({railX, 1.12f - i * .123f, 3.27f + .23f * i}, {.027f, .49f, .027f});
      strut(m, {railX, 1.62f, 3.19f}, {railX, .98f, 4.48f}, .042f, .042f);
      for (float xx = a + .32f; xx < b; xx += .48f)
        leaves(m, {xx, .02f, rng.r(3.72f, 4.16f)}, rng.r(.45f, .83f), true, rng);
    }
    if (!fine) return;
    m.st = stain;
    m.box({c, .87f, .129f}, {.59f, .19f, .043f});
    m.box({c, 2.96f, .129f}, {.59f, .052f, .043f});
    m.st = iron;
    m.box({c + .45f, 1.76f, .181f}, {.026f, .18f, .035f});
    m.st = S(0xffd098, M_GLOW, .55f, .48f);
    for (float x : {c - .97f, c + .97f}) m.box({x, 3.455f, 1.21f}, {.108f, .022f, .108f});
    for (float x : {3.99f, w - .83f}) m.box({x, 2.67f, .12f}, {.094f, .154f, .092f});
    for (float x : {1.85f, 7.9f, 11.4f, 14.78f}) {
      m.st = iron;
      m.cyl({x, deck, 1.92f}, {x, 3.19f, 1.92f}, .032f, .032f, 7);
      m.st = stain;
      m.cyl({x, 1.37f, 1.92f}, {x, 1.46f, 1.92f}, .66f, .66f, 10);
      hold(m, {x - .52f, deck, 1.4f}, {x + .52f, 1.46f, 2.44f}, SF_WOOD);
      m.st = S(0x19264a, M_CLOTH, .86f);
      m.cyl({x, 2.75f, 1.92f}, {x, 3.24f, 1.92f}, 1.27f, .058f, 8);
      m.cyl({x, 2.57f, 1.92f}, {x, 2.75f, 1.92f}, 1.27f, 1.27f, 8);
    }
  }
  // Storybook Gardens. The gatehouse projects from the outer wall, with
  // the wooden leaves under a shallow arch and a grille above them.
  void storybookGate(MB &m, float base, bool fine) {
    const float c = 6.8f;
    const Finish wall = S(0xd8d6ce, M_PLAIN, .83f);
    m.st = wall;
    m.bbox({c - 3.65f, -.5f, -2.09f}, {c + 3.65f, 4.85f, .19f});
    m.bbox({c - 1.43f, -.52f, -1.66f}, {c + 1.43f, 5.04f, .443f});
    m.box({c, 4.77f, .209f}, {3.66f, .09f, .082f});
    m.box({c, 4.98f, .45f}, {1.43f, .072f, .089f});
    for (int i = -6; i <= 6; ++i) {
      const bool centre = abs(i) < 3;
      m.box({c + i * .553f, centre ? 5.165f : 4.97f, centre ? .285f : .042f}, {.137f, .14f, .15f});
    }
    if (fine) {
      hold(m, {c - 3.65f, 0, 0}, {c + 3.65f, 4.85f, .19f}, SF_BRICK, false);
      hold(m, {c - 1.43f, 0, .19f}, {c + 1.43f, 5.04f, .443f}, SF_BRICK, false);
    }
    const float sill = gTown.lift(xform(m.X, {c, 0, .56f})) - base;
    const Finish timber = S(0xad5c37, M_WOOD, .71f);
    m.st = S(0x282527, M_PLAIN, .89f);
    auto top = [](float x) { return 3.17f - .52f * x * x; };
    for (int i = 0; i < 16; ++i) {
      const float x = (i - 8) * .127f, b = x + .127f;
      m.quad({c + x, sill - .18f, .45f}, {c + b, sill - .18f, .45f},
             {c + b, top(b), .45f}, {c + x, top(x), .45f});
    }
    m.st = timber;
    for (float s : {-1.f, 1.f})
      m.box({c + s * .482f, (2.29f + sill) * .5f, .47f}, {.472f, (2.48f - sill) * .5f, .016f});
    if (!fine) return;
    m.box({c, 2.48f, .484f}, {.966f, .052f, .022f});
    for (int j = -5; j <= 5; ++j) {
      const float x = j * .174f, y = top(x) - .039f;
      m.box({c + x, (y + 2.53f) * .5f, .48f}, {.025f, (y - 2.53f) * .5f, .013f});
    }
    for (int j = 0; j < 3; ++j)
      m.box({c, 2.65f + j * .169f, .48f}, {.942f - j * .199f, .018f, .012f});
    m.st = S(0x402b24, M_METAL, .61f);
    for (float s : {-1.f, 1.f})
      m.box({c + s * .081f, sill + 1.19f, .507f}, {.023f, .135f, .035f});
    m.st = S(0xc5a996, M_SIDEWALK, .92f);
    const auto at = [&](float side, int j) {
      const float x = c - .046f * j + side * (1.13f + j * .035f), z = .41f + j * .61f;
      return vec3{x, gTown.lift(xform(m.X, {x, 0, z})) - base + .041f, z};
    };
    for (int j = 0; j < 12; ++j)
      m.quad(at(-1, j), at(-1, j + 1), at(1, j + 1), at(1, j));
    Rng rng(471);
    for (float side : {-1.f, 1.f})
      for (int i = 0; i < 15; ++i) {
        const float x = c - .42f + side * (1.98f + i * .28f), z = rng.r(1.32f, 2.52f);
        const float y = gTown.lift(xform(m.X, {x, 0, z})) - base;
        leaves(m, {x, y + .39f, z}, .61f, true, rng);
        leaves(m, {x, y + .06f, z + 1.56f}, .44f, true, rng);
      }
  }
  // Adelaide Street Wells. Four blue covers stand either side of a single
  // panelled door. The lettering on the concrete belongs to the board.
  void wellsFront(MB &m, float w, float H, float base, bool fine) {
    const float c = w * .5f;
    const Finish cement = S(0xb4ab98, M_STONE, .86f), edge = S(0xc3bba8, M_STONE, .85f);
    m.st = cement;
    m.bbox({0, -.46f, -.01f}, {w, H, .16f});
    m.box({c, 1.76f, .195f}, {1.47f, 1.8f, .074f});
    m.st = edge;
    m.box({c, .12f, .17f}, {c + .048f, .32f, .096f});
    m.box({c, H - .24f, .16f}, {c, .155f, .059f});
    m.box({c, H, .13f}, {c + .023f, .044f, .134f});
    if (fine) {
      m.st = S(0x92897a, M_PLAIN, .8f);
      for (int i = 1; i < 44; ++i)
        m.box({w * i / 44, H - .24f, .218f}, {.005f, .15f, .006f});
    }
    for (float side : {-1.f, 1.f}) {
      const float x = c + side * 1.21f;
      m.st = cement;
      m.box({x, 1.81f, .291f}, {.236f, 1.81f, .093f});
      m.box({x, 1.77f, .387f}, {.17f, 1.77f, .048f});
      m.st = edge;
      m.box({c + side * .644f, 1.62f, .295f}, {.073f, 1.085f, .061f});
      if (fine) disc(m, x, 2.66f, .065f, .442f, S(0x5c5b55, M_METAL, .5f), 12);
      for (int i = 0; i < 2; ++i) {
        const float u = c + side * (2.2f + 1.72f * i);
        m.st = S(0x4e5456, M_METAL, .54f);
        m.box({u, 1.88f, .24f}, {.708f, 1.466f, .055f});
        m.st = S(0x94acc1, M_METAL, .61f);
        m.box({u, 1.88f, .293f}, {.686f, 1.445f, .022f});
        if (!fine) continue;
        for (int j = -2; j <= 2; ++j)
          m.box({u + .246f * j, 1.88f, .317f}, {.013f, 1.434f, .014f});
        if (i) {
          m.st = S(0x737675, M_METAL, .62f);
          m.box({u, 2.76f, .342f}, {.108f, .105f, .028f});
          m.st = S(0xd4cfc4, M_METAL, .55f);
          for (int j = -2; j <= 2; ++j)
            m.box({u, 2.76f + j * .04f, .374f}, {.107f, .011f, .019f});
        }
      }
    }
    m.st = edge;
    m.box({c, 2.68f, .295f}, {.718f, .068f, .061f});
    m.st = S(0x585044, M_PLAIN, .76f);
    m.box({c, 1.58f, .277f}, {.57f, 1.032f, .023f});
    m.st = S(0xe0d6b4, M_PLAIN, .76f);
    m.box({c, 1.548f, .303f}, {.526f, .996f, .014f});
    if (fine) {
      m.st = S(0xcfc39f, M_PLAIN, .75f);
      m.box({c, 1.574f, .32f}, {.387f, .794f, .012f});
      m.st = S(0xe3dbbd, M_PLAIN, .73f);
      m.box({c, 1.574f, .332f}, {.349f, .753f, .012f});
      m.st = S(0x484339, M_METAL, .51f);
      m.box({c - .468f, 1.53f, .348f}, {.022f, .116f, .035f});
    }
    m.st = edge;
    for (int j = 0; j < 4; ++j) {
      const float z = .29f + j * .318f, y = .55f - .14f * j;
      m.bbox({c - 1.075f, -.32f, z}, {c + 1.075f, y, z + .318f}, 4);
      if (fine) lumpSolid(m.X, {c - 1.075f, -.32f, z}, {c + 1.075f, y, z + .318f}, SF_CONCRETE);
      for (float side : {-1.f, 1.f}) {
        const float x = c + side * 1.15f;
        m.bbox({x - .076f, -.33f, z}, {x + .076f, y + .17f, z + .318f}, 4);
      }
    }
    porchSteps(m, base, fine, c, 1.075f, 1.562f, .13f);
  }
  // Florence Street. A paved apron joins both banks of three overhead
  // doors. The small public entrance projects between them.
  void fireHallFront(MB &m, const TownLook &k, float w, float H, float base, bool fine) {
    const Finish frame = S(0x878b8b, M_METAL, .51f);
    const float c = w * .5f;
    if (k.is("firehall", "wing")) {
      // The low wing shares this plane with the six bays. Keep solid
      // masonry between the doors and glaze only the ends of the wing.
      m.st = S(0x74352d, M_BRICK, .86f);
      flatWall(m, 0, w, -.42f, H, .036f);
      m.st = S(0xb8b4ac, M_STONE, .9f);
      flatWall(m, 0, w, -.42f, 1.82f, .053f);
      // The west windows are already modelled as part of the tall hall.
      {
        const float x = 4.9f;
        libraryPane(m, x - 2.4f, x + 2.4f, 1.82f, 3.66f, .077f, x, 0);
        m.st = frame;
        for (int i = -2; i <= 2; ++i)
          m.box({x + i * 1.2f, 2.74f, .109f}, {.033f, .92f, .045f});
        for (float y : {1.82f, 2.66f, 3.66f})
          m.box({x, y, .109f}, {2.43f, .042f, .045f});
      }
    } else if (k.is("firehall", "bay")) {
      m.st = S(0x323d43, M_PLAIN, .14f);
      flatWall(m, 0, w, -.35f, H, .018f);
      m.st = frame;
      m.box({c, .09f, .047f}, {c, .39f, .048f});
      for (int i = 0; i <= 4; ++i)
        m.box({lerp(.044f, w - .044f, i * .25f), H * .5f, .059f}, {.044f, H * .5f, .048f});
      for (int i = 0; i <= 6; ++i)
        m.box({c, lerp(.48f, H - .05f, i / 6.f), .063f}, {c, .05f, .048f});
    } else if (k.is("firehall", "entry")) {
      m.st = S(0xbdbeba, M_METAL, .7f);
      flatWall(m, 0, w, -.55f, H);
      // Set the double doors and transom forward of the small central window.
      m.box({c, 1.72f, .113f}, {1.78f, 1.81f, .176f});
      libraryPane(m, c - 1.62f, c + 1.62f, 0, 3.33f, .3f, c, 0);
      m.st = frame;
      for (float x : {-1.62f, -1.05f, 0.f, 1.05f, 1.62f})
        m.box({c + x, 1.67f, .339f}, {.047f, 1.67f, .042f});
      for (float y : {.12f, 2.24f, 3.33f})
        m.box({c, y, .339f}, {1.63f, .061f, .048f});
      m.box({c, 2.48f, .51f}, {1.89f, .105f, .53f});
      if (fine) for (float d : {-1.f, 1.f})
        m.box({c + .17f * d, 1.13f, .422f}, {.025f, .24f, .055f});
    } else if (fine) {
      shopName(m, "1103", 0, 20.9f, 7.94f, .072f, 1.41f, .34f, 0xdfd3b6, 0, false);
      const auto paving = [&](int i, int j) {
        // Florence Street is slightly skew to the building. Follow the
        // back of the kerb across the full width of the driveway.
        const float x = 1.5f + i * 1.65f, z = lerp(.08f, 24.49f - .0144f * x, j / 18.f);
        return vec3{x, gTown.lift(xform(m.X, {x, 0, z})) - base + .046f, z};
      };
      m.st = S(0x989590, M_STONE, .91f);
      for (int i = 0; i < 24; ++i)
        for (int j = 0; j < 18; ++j)
          m.quad(paving(i, j), paving(i, j + 1), paving(i + 1, j + 1), paving(i + 1, j));
    }
  }
  static void libraryMark(MB m, float x, float cy, float z, unsigned blue) {
    m.st = S(blue);
    // Two offset Ls and the outline of a P above them.
    flatWall(m, x - 1.175f, x - 1.142f, cy + .151f, cy + .435f, z);
    flatWall(m, x - 1.142f, x - 1.034f, cy + .405f, cy + .435f, z);
    flatWall(m, x - 1.142f, x - 1.034f, cy + .223f, cy + .253f, z);
    const auto arc = [&](int j) {
      const float a = PI * (j * .125f - .5f);
      return vec3{x - 1.034f + .091f * cosf(a), cy + .329f + .091f * sinf(a), z};
    };
    for (int i = 0; i < 8; ++i) strip(m, arc(i), arc(i+1), {0,0,1}, .03f);
    for (vec2 p : {vec2{-1.362f,.014f}, vec2{-1.106f,-.092f}}) {
      flatWall(m, x+p.x, x+p.x+.085f, cy+p.y, cy+p.y+.25f, z);
      flatWall(m, x+p.x+.085f, x+p.x+.203f, cy+p.y, cy+p.y+.085f, z);
    }
  }
  // No. 4, Colborne and St James. The pedestrian entrance is in the
  // narrower wing behind the line of the five upstairs windows.
  void colborneHall(MB m, const TownHouse &h, const TownLook &k, int e, float w, float H, bool fine) {
    const Finish brick = townMat(k,k.ink("wall",0xc8b47c)), trim = S(0xe4ddc8,M_STONE,.82f),
                 shade = S(0x4e4641,M_METAL,.57f), glass = S(0x36434e,M_METAL,.29f,.064f,.31f);
    const float x = e == 0 ? w*.5f : k.num("seatx",1.85f);
    const float y = gTown.lift(xform(m.X,{x,0,.36f}))-h.base;
    if (fine) {
      // Full width of the engine door, then a separate path to the porch.
      float reach = 0;
      while (reach < 19) {
        const vec3 p = xform(m.X,{x,0,reach+.36f});
        if (gTown.at(p.x,p.z) == TC_ROAD) break;
        reach += .25f;
      }
      m.st = e == 0 ? S(0x565459,M_ASPHALT,.92f) : S(0xb4afa3,M_STONE,.88f);
      const auto at = [&](int i, int j) {
        const float u = x + (i-2)*(e == 0 ? 1.33f : .34f), z = reach*j/15;
        return vec3{u,gTown.lift(xform(m.X,{u,0,z}))-h.base+.048f,z};
      };
      for (int j=0;j<15 && reach>0;j++) for (int i=0;i<4;i++)
        m.quad(at(i,j),at(i,j+1),at(i+1,j+1),at(i+1,j));
    }
    m.st = brick;
    flatWall(m,0,w,-.44f,H+.28f);
    m.st = trim;
    for (int i=0;i<3;i++) m.box({w*.5f,H-.17f+i*.174f,.12f},{w*.5f+.28f+i*.11f,.081f,.34f+i*.11f});
    auto sash = [&](float u,float a) {
      m.st = shade;
      m.box({u,5.82f,.055f},{a,1.055f,.048f});
      m.st = glass;
      for (float v : {5.307f,6.33f}) flatWall(m,u-a+.043f,u+a-.043f,v-.481f,v+.481f,.114f);
      m.st = trim;
      m.box({u,4.724f,.108f},{a+.059f,.063f,.122f});
      if (fine) {
        m.st = S(0xa69e89,M_METAL,.56f);
        m.box({u,5.82f,.133f},{.013f,1.01f,.014f});
        for (float v : {6.16f,6.50f}) m.box({u,v,.133f},{a,.014f,.014f});
      }
    };
    if (e == 8) {
      sash(x,.524f);
      m.st = trim;
      m.box({x,3.034f,.858f},{1.64f,.163f,.917f});
      m.box({x,3.24f,.836f},{1.71f,.055f,.994f});
      for (float u : {x-1.363f,x+1.363f}) {
        m.cyl({u,y-.11f,1.488f},{u,2.9f,1.488f},.099f,.096f,10);
        if (fine) lumpSolid(m.X,{u-.1f,y-.11f,1.388f},{u+.1f,2.9f,1.588f},SF_BRICK);
      }
      m.st = shade;
      m.box({x,y+1.23f,.084f},{.864f,1.23f,.071f});
      m.st = glass;
      for (int i=-1;i<2;i++) flatWall(m,x+i*.535f-.221f,x+i*.535f+.221f,y+.77f,y+2.34f,.174f);
      m.st = trim;
      m.box({x-.206f,y+1.09f,.215f},{.019f,.15f,.042f});
      for (float v : {.13f,.87f})
        m.box({x+.974f,y+v,1.488f},{.392f,.035f,.043f});
      for (float a : {-.36f,.36f})
        strut(m,{x+.974f-a,y+.14f,1.488f},{x+.974f+a,y+.86f,1.488f},.045f,.045f);
      if (fine) lumpSolid(m.X,{x+.58f,y,1.44f},{x+1.36f,y+.9f,1.54f},SF_WOOD);
      return;
    }
    for (int i=-2;i<=2;i++) sash(x+i*1.405f,.394f);
    m.st = trim;
    if (fine) for (int i=-20;i<=20;i++)
      m.box({x+.199f*i,H-.287f,.163f},{.054f,.084f,.137f});
    for (float side : {-1.f,1.f}) {
      const float u = x+side*3.903f;
      m.st = brick;
      m.box({u,3.54f,.118f},{.422f,3.683f,.119f});
      for (float v : {2.31f,6.81f}) {
        m.st = trim;
        lozenge(m,u,v,.177f,.239f,.25f);
      }
    }
    m.st = trim;
    m.box({x,4.126f,.1f},{1.874f,.478f,.112f});
    for (float side : {-1.f,1.f})
      shopName(m,"4",10,x+side*1.39f,4.14f,.231f,.493f,.673f,0x533832,0,false);
    shopName(m,"FIRE",3,x,4.344f,.239f,1.83f,.364f,0x533832,0,false);
    shopName(m,"HALL",3,x,3.917f,.239f,1.83f,.364f,0x533832,0,false);
    m.st = shade;
    m.box({x,1.78f,.182f},{2.486f,1.821f,.04f});
    shopName(m,"807",0,x,3.478f,.251f,.564f,.174f,0xeceada,0,false);
    for (int i=0;i<8;i++) {
      m.st = S(0x741e1e,M_METAL,.59f);
      const float bot = y+(3.31f-y)*i/8;
      m.box({x,bot+.202f,.237f},{2.392f,.198f,.029f});
      if (i == 5 || i == 6) for (int j=-2;j<=2;j++) {
        m.st = glass;
        flatWall(m,x+.911f*j-.387f,x+.911f*j+.387f,bot+.06f,bot+.345f,.274f);
      }
    }
    if (fine) for (float u : {x-2.23f,x+2.23f}) {
      m.st = shade;
      m.cyl({u,3.97f,.02f},{u,4.08f,.279f},.021f,.021f,8);
      m.cyl({u,4.08f,.279f},{u,4.04f,.423f},.021f,.021f,8);
      m.cyl({u,4.04f,.423f},{u,3.835f,.471f},.021f,.03f,8);
      m.cyl({u,3.81f,.471f},{u,3.855f,.471f},.102f,.056f,10);
      m.st = S(0x891615,M_PLAIN,.39f);
      m.ball({u,3.735f,.471f},{.085f,.089f,.085f},8,5);
    }
  }
  // 449 Wharncliffe South. The metal skirt turns the corner over a shaded walk.
  void craftFarmacy(MB m, const TownHouse &h, const TownLook &k, int e, float w, float H, bool fine) {
    const bool front = e == 0;
    const float x = k.num("seatx", 18.53f);
    const Finish stucco = S(0xa79a91, M_PLAIN, .91f), lap = S(0x837a74, M_WOOD, .83f),
                 dark = S(0x36363c, M_METAL, .53f), edge = S(0x24242b, M_METAL, .56f),
                 frame = S(0xb4b1a8, M_METAL, .51f), pane = S(0x43505b, M_METAL, .29f, .083f, .32f);
    const vec2 door = h.p[1] + norm(h.p[0]-h.p[1]) * x;
    const float floor = gTown.lift(door.x,door.y) - h.base + .046f;
    m.st = lap;
    flatWall(m,0,w,-.44f,H,.008f);
    if (fine) {
      m.st = S(0x5e5654,M_WOOD,.76f);
      for (float y = .08f; y < 2.8f; y += .154f) flatWall(m,0,w,y,y+.015f,.018f);
    }
    const float lo = front ? -.14f : -1.58f, hi = w + (front ? 1.58f : .14f);
    m.st = stucco;
    m.bbox({front ? lo : 0.f,2.71f,0},{front ? w+1.22f : hi,3.21f,1.22f},0);
    if (fine) hold(m,{lo,2.71f,0},{hi,H,1.32f},SF_METAL,false);
    m.st = dark;
    m.bbox({front ? lo : 0.f,3.18f,0},{front ? w+1.32f : hi,H,1.32f},0);
    m.box({(lo+hi)*.5f,3.23f,1.443f},{(hi-lo)*.5f,.085f,.159f});
    // Mitred joint at the outer corner.
    const float l = front ? lo : -1.32f, r = front ? w+1.32f : hi;
    m.quad({lo,3.31f,1.58f},{hi,3.31f,1.58f},{r,H,1.32f},{l,H,1.32f});
    m.st = edge;
    m.box({(l+r)*.5f,H,1.30f},{(r-l)*.5f,.043f,.075f});
    if (fine) {
      const int n = (int)roundf((r-l)/.59f);
      for (int i=0; i<=n; ++i) {
        const float t = (float)i/n;
        strut(m,{lerp(lo,hi,t),3.3f,1.59f},{lerp(l,r,t),H,1.337f},.021f,.021f);
      }
    }
    m.st = S(0x9c968e,M_STONE,.85f);
    m.bbox({0,floor-.51f,0},{front ? hi-.15f : w,floor,1.43f},0);
    if (fine) hold(m,{0,floor-.51f,0},{front ? hi-.15f : w,floor,1.43f},SF_BRICK,false);
    auto post = [&](float u) {
      m.st = stucco;
      m.cyl({u,floor,1.18f},{u,2.74f,1.18f},.156f,.156f,12);
      if (fine) lumpSolid(m.X,{u-.15f,floor,1.03f},{u+.15f,2.74f,1.33f},SF_BRICK);
    };
    if (!front) {
      for (float u : {1.82f,4.87f,7.92f}) post(u);
      return;
    }
    for (float u : {.32f,3.39f,6.46f,9.53f,12.6f,15.67f,w+1.18f}) post(u);
    auto window = [&](float a,float b,int n,float y) {
      m.st = frame;
      m.bbox({a,y,.021f},{b,2.62f,.09f},0);
      m.st = pane;
      for (int i=0;i<n;i++) {
        const float p = (b-a-.055f)/n, u = a+.055f+i*p;
        flatWall(m,u,u+p-.055f,y+.07f,2.555f,.105f);
      }
    };
    window(2.19f,5.12f,3,floor+.55f);
    window(7.16f,9.18f,2,floor+.55f);
    window(12.46f,16.95f,4,floor+.55f);
    window(x-1.22f,x+1.66f,3,floor+.025f);
    m.st = frame;
    m.box({x+.22f,2.39f,.129f},{1.41f,.037f,.029f});
    m.box({x,1.09f,.16f},{.47f,.039f,.035f});
    m.box({x-.395f,1.15f,.198f},{.027f,.24f,.035f});
    m.st = edge;
    m.box({x-1.43f,1.24f,.096f},{.129f,.277f,.044f});
    shopName(m,"449",3,w+.334f,2.932f,1.243f,.574f,.25f,0x211f23,0,false);
    // Raised arch above the entrance, blank even on the opening photograph.
    m.st = edge;
    m.bbox({x-1.195f,2.61f,1.16f},{x+1.195f,3.785f,1.84f},0);
    arch(m,x,2.61f,2.39f,2.37f,1.845f,edge,false,12);
    for (int i=0;i<24;i++) {
      auto rim = [&](int j,float z) {
        const float t = j*PI/24;
        return vec3{x+1.195f*cosf(t),3.785f+1.195f*sinf(t),z};
      };
      m.quad(rim(i,1.317f),rim(i+1,1.317f),rim(i+1,1.846f),rim(i,1.846f));
    }
    arch(m,x,2.626f,2.11f,2.19f,1.86f,dark,false,12);
    if (!fine) return;
    m.st = edge;
    for (float u : {x-1.135f,x+1.135f}) m.box({u,3.225f,1.77f},{.068f,.613f,.185f});
    for (int i=0;i<24;i++) {
      auto pt = [&](float t) { return vec3{x+1.13f*cosf(t),3.786f+1.13f*sinf(t),1.888f}; };
      strut(m,pt(i*PI/24),pt((i+1)*PI/24),.073f,.073f);
    }
    m.st = S(0xe6e1d7,M_PLAIN,.79f);
    flatWall(m,x-.21f,x+.196f,1.51f,1.99f,.185f);
    for (float u : {10.7f,14.5f,17.64f,w+.48f}) {
      m.st = edge;
      m.cyl({u,2.64f,.739f},{u,2.711f,.739f},.11f,.11f,10);
      m.st = S(0xffe6ba,M_PLAIN,.75f,.32f);
      m.cyl({u,2.626f,.739f},{u,2.65f,.739f},.087f,.087f,10);
    }
  }
  // Byron. The walk up from the parking lot turns past the planting bed.
  void byronBranch(MB m, const TownHouse &h, const TownLook &k, float w, float H, bool fine) {
    const float x = k.num("seatx", 12.48f);
    const auto grade = [&](float u, float d) { return gTown.lift(xform(m.X, {u, 0, d})) - h.base; };
    const float y = grade(x, .8f);
    const Finish brick = townMat(k, k.ink("wall", 0x804a38)), frame = S(0x252325, M_METAL, .52f),
                 glass = S(0x394751, M_METAL, .3f, .079f, .32f), cap = S(0x524f4e, M_METAL, .58f),
                 stone = S(0xb4a894, M_STONE, .88f);
    m.st = brick;
    flatWall(m, 0, w, -.55f, H, .017f);
    auto pier = [&](float a, float b, float d, float t) {
      m.st = brick;
      m.bbox({a, -.45f, 0}, {b, t, d}, 0);
      m.st = cap;
      m.bbox({a - .025f, t, -.03f}, {b + .025f, t + .106f, d + .035f}, 0);
      if (fine) lumpSolid(m.X, {a, -.45f, 0}, {b, t + .1f, d}, SF_BRICK);
    };
    pier(3.5f, 6.58f, 1.17f, 4.03f);
    pier(7.08f, 7.32f, 1.64f, 4.7f);
    pier(13.74f, w, 1.41f, H);
    m.st = frame;
    m.bbox({7.32f, y - .19f, 0}, {13.74f, y + 2.95f, .123f}, 0);
    m.box({1.78f, y + 3.04f, .88f}, {1.76f, .12f, .9f});
    m.box({1.77f, y + 1.38f, .07f}, {1.71f, 1.57f, .046f});
    m.st = glass;
    for (int j = 0; j < 4; ++j) {
      const float a = .12f + j * .835f;
      flatWall(m, a, a + .75f, y + .23f, y + 2.88f, .152f);
    }
    for (int j = 0; j < 3; ++j) {
      const float a = 7.43f + j * 1.31f;
      flatWall(m, a, a + 1.22f, y + .836f, y + 2.84f, .155f);
      m.st = S(0x657277, M_METAL, .39f, .041f);
      flatWall(m, a, a + 1.22f, y + .11f, y + .76f, .155f);
      m.st = glass;
    }
    for (float s : {-1.f, 1.f}) {
      const float u = x + s * .552f;
      flatWall(m, u - .48f, u + .48f, y + .215f, y + 2.38f, .16f);
      flatWall(m, u - .48f, u + .48f, y + 2.48f, y + 2.84f, .16f);
    }
    m.st = S(0x613e36, M_METAL, .72f);
    m.bbox({7.32f, y + 2.94f, 0}, {13.74f, y + 4.36f, 1.25f}, 0);
    if (fine) {
      m.st = S(0x482f2a, M_METAL, .74f);
      for (float u = 7.44f; u < 13.73f; u += .24f) flatWall(m, u, u + .012f, y + 2.94f, y + 4.36f, 1.259f);
      lumpSolid(m.X, {7.32f, y + 2.94f, 0}, {13.74f, y + 4.36f, 1.25f}, SF_METAL);
    }
    m.st = cap;
    m.box({10.53f, y + 4.39f, .66f}, {3.21f, .047f, .67f});
    m.box({10.53f, y + 3.74f, 1.334f}, {1.91f, .404f, .092f});
    m.st = S(0xedebea, M_PLAIN, .67f, .049f);
    flatWall(m, 8.67f, 12.39f, y + 3.38f, y + 4.1f, 1.439f);
    const unsigned blue = 0x22334f;
    shopName(m, "London Public", 8, 10.236f, y + 3.923f, 1.45f, 1.567f, .144f, blue, 0, false);
    shopName(m, "Library", 8, 10.135f, y + 3.653f, 1.45f, 1.37f, .252f, blue, 0, false);
    shopName(m, "Byron", 8, 11.587f, y + 3.635f, 1.45f, .84f, .16f, blue, 0, false);
    if (!fine) return;
    libraryMark(m, 10.296f, y + 3.613f, 1.45f, blue);
    m.st = stone;
    m.box({5.68f, y + 1.54f, 1.214f}, {.397f, 1.019f, .053f});
    m.box({5.68f, y + 1.71f, 1.311f}, {.042f, .601f, .053f});
    m.box({5.68f, y + 1.991f, 1.311f}, {.246f, .043f, .053f});
    m.st = frame;
    m.box({5.68f, y + .779f, 1.29f}, {.312f, .196f, .047f});
    m.box({5.89f, 3.82f, 1.25f}, {.054f, .33f, .06f});
    strut(m, {5.89f, 3.51f, 1.25f}, {4.41f, 2.81f, 1.25f}, .105f, .107f);
    m.box({4.41f, 1.44f, 1.25f}, {.054f, 1.39f, .061f});
    for (float s : {-1.f, 1.f}) m.box({x + s * .117f, y + 1.18f, .219f}, {.03f, .21f, .048f});
    m.st = S(0xe2dfd4, M_PLAIN, .88f);
    flatWall(m, x - .68f, x - .419f, y + 1.36f, y + 1.75f, .177f);
    // Keep the pavement and both handrails on the same grade as the player.
    const auto pt = [&](float u, float d) { return vec3{u, grade(u, d) + .041f, d}; };
    m.st = S(0xb2aa9c, M_SIDEWALK, .85f);
    for (int i = 0; i < 8; ++i) {
      const float d = .11f + i * .94f, a = i < 3 ? 7.34f : 11.26f;
      m.quad(pt(a, d), pt(a, d + .94f), pt(13.71f, d + .94f), pt(13.71f, d));
    }
    // A low curb keeps the planting bed clear of the paved apron.
    const vec3 soil{0, .072f, 0};
    const auto curb = [&](vec3 a, vec3 b) {
      m.st = stone;
      const vec3 up{0, .026f, 0};
      strut(m, a + up, b + up, .118f, .216f, true);
    };
    for (int i = 0; i < 10; ++i) {
      const float u = 1.12f + i;
      const vec3 a = pt(u, 3.04f), b = pt(u, 6.38f), c = pt(u + 1, 6.38f), e = pt(u + 1, 3.04f);
      m.st = S(0x483428, M_PLAIN, .96f);
      m.quad(a + soil, b + soil, c + soil, e + soil);
      curb(a, e);
      curb(b, c);
      if (!i) curb(a, b);
      if (i == 9) curb(e, c);
    }
    m.st = frame;
    const vec3 rise{0, .87f, 0};
    const auto upright = [&](vec3 a) {
      strut(m, a - vec3{0,.16f,0}, a + rise, .043f, .043f);
      m.box(a - vec3{0,.032f,0}, {.062f,.06f,.062f});
    };
    for (float u : {11.3f, 13.66f}) {
      for (int i = 0; i < 5; ++i) {
        const float d = 2.92f + i * 1.153f;
        const vec3 a = pt(u, d);
        upright(a);
        if (i) strut(m, pt(u, d - 1.153f) + rise, a + rise, .052f, .052f);
      }
      if (u < x) {
        const vec3 a = pt(7.46f, 2.92f);
        upright(a);
        upright(pt(9.38f, 2.92f));
        strut(m, a + rise, pt(u, 2.92f) + rise, .052f, .052f);
      }
    }
    Rng r(1295);
    for (int i = 0; i < 18; ++i) {
      const vec3 a = pt(r.r(1.63f, 10.56f), r.r(3.61f, 5.81f)) + soil;
      leaves(m, a, r.r(.29f, .55f), false, r);
    }
  }
  // The library is on the low side of Lambeth Arena. Measure the entrance
  // from the pavement here, not the datum at the other end of the rink.
  void lambethBranch(MB m, const TownHouse &h, const TownLook &k, int e, float w, float H, bool fine) {
    const bool entry = e == (int)k.num("seatwall", -1);
    const float x = k.num("seatx", 0);
    const auto grade = [&](float a, float d) { return gTown.lift(xform(m.X, {a, 0, d})) - h.base; };
    const float y = grade(entry ? x : w * .5f, .92f);
    const Finish block = S(0xaaa9a1, M_STONE, .86f, 0, .66f), frame = S(0x232529, M_METAL, .56f),
                 glass = S(0x475561, M_METAL, .26f, .073f, .31f), slat = S(0x695c54, M_METAL, .65f);
    m.st = block;
    flatWall(m, 0, w, y - .38f, H, .022f);
    const float ledge = y + 3.45f;
    m.st = frame;
    m.box({w * .5f, (H + ledge) * .5f, .16f}, {w * .5f, (H - ledge) * .5f, .15f});
    m.st = slat;
    const int n = std::max(3, (int)roundf((H - ledge) / .195f));
    for (int i = 0; i < n; ++i)
      m.box({w * .5f, lerp(ledge, H, (i + .5f) / n), .333f}, {w * .5f, .062f, .057f});
    for (float u = 1.52f; u < w - .91f; u += 2.48f) {
      if (entry && fabsf(u - x) < 3.43f) continue;
      m.st = frame;
      m.box({u, y + 1.97f, .059f}, {.53f, .872f, .044f});
      m.st = glass;
      flatWall(m, u - .45f, u + .45f, y + 1.18f, y + 2.77f, .115f);
    }
    if (!entry) return;

    m.st = block;
    m.box({x, ledge + 1.305f, .81f}, {2.89f, 1.31f, .83f});
    for (float s : {-1.f, 1.f}) {
      const float u = x + s * 2.65f;
      m.box({u, y + 1.63f, .81f}, {.24f, 1.83f, .83f});
      if (fine) lumpSolid(m.X, {u - .24f, y - .2f, 0}, {u + .24f, ledge, 1.64f}, SF_BRICK);
    }
    if (fine) {
      m.st = S(0x838281, M_STONE, .87f);
      for (int j = -22; j <= 22; ++j) {
        const float bottom = abs(j) > 18 ? y - .13f : ledge;
        flatWall(m, x + j * .129f - .009f, x + j * .129f + .009f, bottom, ledge + 2.6f, 1.65f);
      }
      lumpSolid(m.X, {x - 2.89f, ledge, 0}, {x + 2.89f, ledge + 2.61f, 1.64f}, SF_BRICK);
    }
    m.st = frame;
    m.box({x, ledge + 2.61f, .81f}, {2.93f, .059f, .89f});
    m.box({x, y + 1.362f, .092f}, {2.409f, 1.39f, .064f});
    for (int j = -1; j <= 1; ++j) {
      const float a = x + j * 1.5f, b = j ? .843f : .52f;
      m.st = glass;
      flatWall(m, a - b, a + b, y + .956f, y + 2.597f, .169f);
      flatWall(m, a - b, a + b, y + .25f, y + .758f, .169f);
    }
    if (fine) {
      // Reflected pavement across the lower lights, and a pair of push plates.
      m.st = S(0x747779, M_METAL, .35f, .045f);
      for (float s : {-1.f, 1.f}) {
        const float u = x + s * 1.5f;
        flatWall(m, u - .843f, u + .843f, y + .25f, y + .758f, .176f);
      }
      m.st = S(0x293a54, M_METAL, .4f);
      for (float s : {-1.f, 1.f}) {
        const float u = x + s * 2.563f;
        m.box({u, y + 1.08f, 1.694f}, {.06f, .104f, .035f});
        m.st = S(0xb9b8ac, M_METAL, .55f);
        m.cyl({u,y+1.08f,1.728f}, {u,y+1.08f,1.749f}, .043f, .043f, 10, true);
        m.st = S(0x293a54, M_METAL, .4f);
      }
      for (float u : {x - 1.92f, x + .98f}) {
        m.st = S(0xb3b4a9, M_PLAIN, .82f, .08f);
        flatWall(m, u - .132f, u + .132f, y + 1.08f, y + 1.43f, .19f);
        m.st = S(0x414e63);
        for (int i = 0; i < 4; ++i) {
          const float top = y + 1.39f - i * .055f;
          flatWall(m, u - .096f, u + .096f, top - (i ? .011f : .03f), top, .196f);
        }
      }
    }
    m.st = S(0x9c9689, M_METAL, .43f);
    m.box({x + .516f, y + 1.08f, .207f}, {.025f, .216f, .035f});
    const float cy = ledge + 1.36f;
    m.st = slat;
    m.box({x, cy, 1.74f}, {1.782f, .574f, .111f});
    m.st = S(0xe3e5e6, M_PLAIN, .67f, .035f);
    flatWall(m, x - 1.73f, x + 1.73f, cy - .521f, cy + .521f, 1.864f);
    const unsigned blue = 0x233e70;
    shopName(m, "London Public", 8, x + .247f, cy + .341f, 1.89f, 2.19f, .188f, blue, 0, false);
    shopName(m, "Library", 8, x + .23f, cy, 1.89f, 2.27f, .348f, blue, 0, false);
    shopName(m, "Lambeth", 8, x, cy - .364f, 1.89f, 1.86f, .149f, blue, 0, false);
    if (!fine) return;
    libraryMark(m, x, cy, 1.89f, blue);
    m.st = S(0x9f9b93, M_SIDEWALK, .8f);
    const auto pt = [&](float u, float d) { return vec3{x + u, grade(x + u, d) + .032f, d}; };
    for (int i = 0; i < 5; ++i) {
      const float d = .09f + i * 1.24f;
      m.quad(pt(-2.94f,d), pt(-2.94f,d+1.24f), pt(2.94f,d+1.24f), pt(2.94f,d));
    }
    Rng r(7112);
    for (float s : {-1.f, 1.f}) {
      const vec3 p = pt(s * 2.63f, 2.02f);
      m.st = frame;
      m.box(p + vec3{0,.325f,0}, {.243f,.347f,.243f});
      lumpSolid(m.X, p - vec3{.243f,.03f,.243f}, p + vec3{.243f,.67f,.243f});
      leaves(m, p + vec3{0,.66f,0}, .33f, false, r);
      if (homeTime(gEnv.day) == HT_GREEN) for (int i = 0; i < 9; ++i) {
        const vec3 c = p + vec3{.196f * cosf(2.4f*i),r.r(.81f,.934f),.196f * sinf(2.4f*i)};
        m.st = S(i % 3 ? 0xc83550 : 0xe9b66c, M_PLAIN, .76f);
        m.ball(c, {.038f,.029f,.042f}, 6, 4);
      }
    }
    for (float u = .62f; u < x - 3.31f; u += .6f) {
      const vec3 base = pt(u - x, .84f);
      leaves(m, base, .56f, false, r);
      if (u > x - 4.7f) leaves(m, base + vec3{0,.3f,0}, .71f, false, r);
    }
    for (float v : {.55f,1.13f,1.67f}) {
      leaves(m, pt(3.54f, v), .677f, false, r);
    }
  }
  // The four shafts at 353 Richmond have flutes. Those at 430 Elizabeth are smooth.
  void porticoShaft(MB m, float x, float bottom, float top, float z, float r, Finish stone, bool fluted, bool fine) {
    m.st = stone;
    const int n = fine ? 20 : 10;
    const float a = bottom + .57f*r, b = top - .94f*r;
    m.box({x,bottom+.125f*r,z},{1.22f*r,.125f*r,1.22f*r});
    m.cyl({x,bottom+.25f*r,z},{x,a,z},1.18f*r,r,n);
    m.cyl({x,a,z},{x,b,z},r,.87f*r,n,false);
    m.cyl({x,b,z},{x,top-.25f*r,z},.88f*r,1.19f*r,n);
    m.box({x,top-.125f*r,z},{1.27f*r,.125f*r,1.27f*r});
    if (!fine) return;
    hold(m,{x-r,bottom,z-r},{x+r,top,z+r},SF_CONCRETE,false);
    for (float y : {a,b,b+.14f*r,top-.31f*r}) {
      const float lip = (y == a ? 1.07f : y > b+.2f*r ? 1.21f : .96f)*r;
      m.cyl({x,y-.045f*r,z},{x,y+.045f*r,z},lip,lip,n);
    }
    if (fluted) for (int j=0;j<n;j++) {
      const float angle = TAU*j/n;
      const vec3 u{cosf(angle),0,sinf(angle)};
      m.cyl(vec3{x,a+.04f,z}+u*(.98f*r),vec3{x,b-.03f,z}+u*(.85f*r),.038f,.034f,6,false);
    }
  }

  // Twin entrances at 892 and 898 Dundas. The tattoo studio and florist
  // share the east door, with a single tall sign over the door and sidelight.
  void villageShops(MB m, const TownHouse &h, float w, float H, bool fine) {
    const TownLook &k = gTown.looks[h.look];
    const float c = w*.5f, deck = .39f;
    const Finish black = S(0x1d1e22,M_METAL,.69f), silver = S(0xadada9,M_METAL,.42f),
                 stone = S(0xa29e96,M_PLAIN,.86f), slate = S(0x303237,M_ROOF,.84f);
    m.st = townMat(k,0x36383d);
    flatWall(m,0,w,-.65f,H);
    m.st = black;
    m.bbox({-.24f,H-.13f,-.1f},{w+.24f,H+.02f,.34f});
    m.bbox({-.16f,H-.22f,0},{w+.16f,H-.125f,.19f});
    m.st = stone;
    const vec3 lo{c-2.16f,-.56f,0}, hi{c+2.16f,deck,1.32f};
    m.bbox(lo,hi);
    if (fine) hold(m,lo,hi,SF_CONCRETE,false);
    const vec2 foot = porchSteps(m,h.base+CURB,fine,c,2.16f,hi.z,deck);
    const unsigned white = 0xf8f7f4;
    for (int side : {-1,1}) {
      const bool east = side > 0;
      const float sign = c+side*1.1f, door = k.num(east ? "seatx" : "seatx3",c+side*1.56f);
      const float window = c+side*3.84f;
      const Town::Shop *shop = nullptr;
      for (auto &s : h.shop) if (k.is(east ? "seatname2" : "seatname3",gTown.text(s.name))) shop = &s;
      auto glass = [&](float x, float hw, float y, float top, bool display) {
        m.st = silver;
        m.bbox({x-hw,y,0},{x+hw,top,.087f});
        const float a=x-hw+.043f,b=x+hw-.043f,t=top-.046f,f=y+.053f;
        if (fine) {
          m.st = shopGlass(shop,east ? 'g' : 'r',h.seed);
          // Use the flower bench only at the display window, leaving the entry clear.
          const float u = (east ? (display ? 59 : 67) : 62)*25.2f+10-sign;
          m.quadUV({a,f,.097f},{b,f,.097f},{b,t,.097f},{a,t,.097f},{u+a,f-deck,u+b,t-deck});
        } else {
          m.st = S(0x353940,M_METAL,.24f);
          flatWall(m,a,b,f,t,.097f);
        }
      };
      glass(door,.494f,deck,2.59f,false);
      glass(door-side*.943f,.449f,deck,2.59f,false);
      glass(window,.768f,.49f,2.59f,true);
      m.st = silver;
      m.box({window,4.32f,.046f},{.768f,.846f,.052f});
      m.st = S(0x919595,M_METAL,.48f);
      flatWall(m,window-.719f,window+.719f,3.52f,5.12f,.109f);
      m.st = black;
      m.box({window,3.43f,.084f},{.815f,.046f,.087f});
      m.box({sign,4.07f,.14f},{1.041f,1.461f,.149f});
      if (east) {
        shopName(m,"Grow &",10,sign-.145f,4.78f,.303f,1.42f,.345f,white,0,false);
        shopName(m,"Bloom Co.",10,sign+.07f,4.41f,.307f,1.61f,.33f,white,0,false);
        m.st = S(white,M_PLAIN,.82f);
        m.box({sign,4.077f,.302f},{.776f,.012f,.008f});
        shopName(m,"Village",4,sign,3.719f,.307f,1.55f,.454f,white,0,false);
        shopName(m,"T A T T O O",0,sign,3.337f,.303f,1.03f,.145f,white,0,false);
        shopName(m,"C O M P A N Y",0,sign,3.16f,.303f,.92f,.094f,white,0,false);
      } else {
        shopName(m,"BYRNE",2,sign,4.28f,.303f,1.56f,.31f,white,0,false);
        shopName(m,"EATS",2,sign,3.891f,.303f,1.32f,.31f,white,0,false);
      }
      // Two low dormers in the south slope.
      const float d=c+side*2.06f;
      m.st = black;
      m.bbox({d-.77f,H,-3.57f},{d+.77f,H+1.42f,-.94f});
      m.st = silver;
      m.box({d,H+.955f,-.919f},{.539f,.351f,.043f});
      m.st = S(0x4c5358,M_METAL,.29f);
      flatWall(m,d-.48f,d+.48f,H+.66f,H+1.25f,-.866f);
      m.st = slate;
      for (int i : {-1,1}) {
        const float x=d+i*.9f,a=i>0 ? -.76f : -3.98f,b=i>0 ? -3.98f : -.76f;
        m.quad({d,H+1.84f,a},{x,H+1.39f,a},{x,H+1.39f,b},{d,H+1.84f,b});
        strut(m,{d,H+1.84f,-.76f},{x,H+1.39f,-.76f},.084f,.084f);
      }
      m.quad({d-.77f,H+1.41f,-.94f},{d+.77f,H+1.41f,-.94f},{d,H+1.82f,-.94f},{d,H+1.82f,-.94f});
      if (!fine) continue;
      m.st = S(0x656669,M_METAL,.46f);
      for (int i=0;i<25;i++) m.box({window,3.552f+i*.064f,.116f},{.715f,.006f,.006f});
      m.st = silver;
      const float grip=door-side*.39f;
      m.box({door,1.352f,.105f},{.467f,.013f,.01f});
      m.cyl({grip,1.32f,.192f},{grip,1.57f,.192f},.017f,.017f,8);
      for (float y : {1.32f,1.57f}) m.cyl({grip,y,.089f},{grip,y,.192f},.017f,.017f,8);
      shopName(m,east ? "898" : "892",0,door+.094f,.724f,.121f,.42f,.174f,white,0,false);
      shopName(m,"DUNDAS STREET",0,door+.025f,.567f,.121f,.722f,.067f,white,0,false);
      Rng rng(east ? 898 : 892);
      const vec3 p{c+side*1.934f,foot.y,foot.x-.179f};
      m.st = S(0x797b76,M_PLAIN,.76f);
      m.cyl(p,p+vec3{0,.18f,0},.128f,.077f,12);
      m.cyl(p+vec3{0,.18f,0},p+vec3{0,.44f,0},.077f,.19f,12);
      m.cyl(p+vec3{0,.44f,0},p+vec3{0,.48f,0},.205f,.205f,12);
      leaves(m,p+vec3{0,.43f,0},.39f,true,rng);
      for (int i=0;i<9;i++) {
        const float x=c+side*(2.47f+.355f*i),z=rng.r(.57f,1.34f);
        leaves(m,{x,gTown.lift(xform(m.X,{x,0,z}))-h.base-CURB,z},rng.r(.46f,.88f),true,rng);
      }
    }
    if (fine) {
      m.st = silver;
      for (float z : {.27f,1.25f}) m.cyl({c,deck,z},{c,deck+.89f,z},.021f,.021f,8);
      m.cyl({c,deck+.89f,.27f},{c,deck+.89f,1.25f},.024f,.024f,8);
      m.cyl({c,deck+.89f,1.25f},{c,foot.y+.89f,foot.x-.13f},.024f,.024f,8);
      m.cyl({c,foot.y,foot.x-.13f},{c,foot.y+.89f,foot.x-.13f},.021f,.021f,8);
    }
  }
  // Unique Food Attitudes, 697 Dundas. Silver panels frame three panes
  // and a narrow wood door with a transom.
  static void uniqueFood(MB m, const TownHouse &h, float w, float H, bool fine) {
    const TownLook &k = gTown.looks[h.look];
    const float door = k.num("seatx",6.72f), left = 1.79f, right = door-.49f;
    const float y = fine ? gTown.lift(xform(m.X,{door,0,.32f}))-h.base+.024f : 0;
    const Finish silver = S(0xbabcc3,M_METAL,.57f), rail = S(0x93959b,M_METAL,.38f);
    m.st = S(0x9b968e,M_PLAIN,.88f);
    m.bbox({0,-.65f,-.14f},{w,y,.066f});
    m.st = S(0xf6efed,M_PLAIN,.81f);
    m.bbox({0,y,-.15f},{w,H,.025f});
    m.st = S(0x4d4c4e,M_METAL,.62f);
    m.bbox({0,y,.016f},{.54f,H,.227f});
    m.bbox({w-.54f,y,.016f},{w,H,.227f});
    m.bbox({.53f,H-.54f,.016f},{w-.53f,H,.227f});
    m.st = silver;
    for (float x : {.27f,w-.27f})
      for (int i=0;i<3;i++)
        m.bbox({x-.27f,y+i*(H-y)/3+.005f,.026f},{x+.27f,y+(i+1)*(H-y)/3-.005f,.246f});
    const float bay = (w-1.08f)/6;
    for (int i=0;i<6;i++) {
      const float x = .54f+bay*i;
      m.bbox({x+.005f,H-.54f,.026f},{x+bay-.005f,H,.246f});
    }
    shopName(m,"Unique Food Attitudes",10,3.39f,3.033f,.047f,4.39f,.397f,0x211f22,0,false);
    shopName(m,"697",0,7.194f,2.991f,.047f,.51f,.265f,0x211f22,0,false);
    m.st = rail;
    m.bbox({left-.04f,.79f,.026f},{right+.028f,2.619f,.089f});
    m.bbox({right-.026f,y,.026f},{door+.53f,2.619f,.093f});
    m.st = S(0xdcaa8b,M_WOOD,.71f);
    m.bbox({right+.042f,y+.025f,.094f},{door+.463f,y+2.16f,.126f});
    const Town::Shop *shop = nullptr;
    for (auto &s : h.shop) if (k.is("seatname",gTown.text(s.name))) shop = &s;
    auto glass = [&](float a, float b, float foot, float top, float z) {
      if (fine) {
        m.st = shopGlass(shop,'r',h.seed);
        const float u = 62*25.2f+7;
        m.quadUV({a,foot,z},{b,foot,z},{b,top,z},{a,top,z},{u+a,foot-y,u+b,top-y});
      } else {
        m.st = S(0x404449,M_METAL,.28f);
        flatWall(m,a,b,foot,top,z);
      }
    };
    for (int i=0;i<3;i++) {
      const float a = lerp(left,right,i/3.f), b = lerp(left,right,(i+1)/3.f);
      glass(a+.026f,b-.026f,.836f,2.552f,.102f);
    }
    glass(right+.036f,door+.454f,y+2.205f,2.562f,.112f);
    glass(door-.167f,door+.071f,y+.256f,y+1.93f,.135f);
    m.st = silver;
    m.bbox({left-.048f,2.609f,.022f},{right+.096f,2.764f,.163f});
    if (!fine) return;
    m.st = rail;
    for (int i=0;i<=3;i++) {
      const float x = lerp(left,right,i/3.f);
      m.box({x,1.694f,.107f},{.029f,.904f,.021f});
    }
    const float grip = door-.32f;
    m.cyl({grip,y+.24f,.214f},{grip,y+2.02f,.214f},.015f,.015f,8);
    for (float v : {.4f,1.87f})
      m.cyl({grip,y+v,.121f},{grip,y+v,.214f},.016f,.016f,8);
  }

  // Hangar9 occupies two bays beneath the tan brick office floors on Richmond.
  static void hangarShop(MB m, const TownHouse &h, float c, bool fine) {
    const Finish frame = S(0x19191e,M_METAL,.42f), canvas = S(0x22232a,M_PLAIN,.85f);
    const float half = 6.34f, door = .615f;
    const float y = fine ? gTown.lift(xform(m.X,{c,0,.39f})) - h.base + .025f : 0;
    const Town::Shop *shop = nullptr;
    for (auto &s : h.shop) if (!strcmp(gTown.text(s.name),"HANGAR9")) shop = &s;
    m.st = frame;
    m.bbox({c-half,y-.64f,-.49f},{c+half,3.04f,.11f});
    m.box({c,2.754f,.39f},{half,.044f,.39f});
    m.st = canvas;
    m.bbox({c-half,2.79f,.73f},{c+half,3.706f,.79f});
    m.quad({c-half,3.706f,.79f},{c+half,3.706f,.79f},{c+half,4,.33f},{c-half,4,.33f});
    for (float d : {-1.f,1.f}) {
      const float x = c+half*d;
      m.quad({x,2.78f,.39f-.36f*d},{x,2.78f,.39f+.36f*d},{x,3.708f,.39f+.36f*d},{x,3.708f,.39f-.36f*d});
      m.quad({x,3.703f,.56f-.23f*d},{x,3.703f,.56f+.23f*d},{x,4,.33f},{x,4,.33f});
    }
    // White double-stroke H and the small loops of the monogram.
    const auto mark = [&](float x, float y0, float z, float size) {
      m.st = S(0xfaf9f1,M_PLAIN,.61f,.08f);
      const auto line = [&](float a, float b, float u, float v) {
        strip(m,{x+a*size,y0+b*size,z},{x+u*size,y0+v*size,z},{0,0,1},size*.045f);
      };
      const auto ring = [&](float a, float b, float r, int n) {
        for (int i=0;i<n;i++) {
          float t = i*TAU/n, u = (i+1)*TAU/n;
          line(a+r*cosf(t),b+r*sinf(t),a+r*cosf(u),b+r*sinf(u));
        }
      };
      ring(0,0,1,36);
      for (float d : {-1.f,1.f}) {
        for (float a : {.29f,.46f}) line(a*d,-.59f,a*d,.59f);
        line(-.46f,.086f*d,.46f,.086f*d);
        for (float b : {-.59f,.59f}) line(.2f*d,b,.55f*d,b);
        if (fine) {
          ring(1.06f*d,0,.074f,8);
          for (float b : {-.68f,.68f}) ring(.375f*d,b,.076f,8);
        }
      }
    };
    const auto glass = [&](float l, float r, float bottom, float top) {
      if (fine) {
        m.st = shopGlass(shop,'c',h.seed);
        const float u = (56+10)*25.2f+12-c;
        m.quadUV({l,bottom,.14f},{r,bottom,.14f},{r,top,.14f},{l,top,.14f},{l+u,bottom-y,r+u,top-y});
      } else {
        m.st = S(0x44434a,M_METAL,.24f);
        flatWall(m,l,r,bottom,top,.14f);
      }
    };
    glass(c-half,c+half,y+.088f,2.71f);
    for (float d : {-1.f,1.f}) {
      const float x = c+(half+door)*.5f*d;
      for (int i=0;i<=3;i++) {
        const float v = c+d*lerp(door,half,i/3.f);
        m.st = frame;
        m.box({v,(2.71f+y)*.5f,.161f},{i==0?.057f:.031f,(2.71f-y)*.5f,.047f});
      }
      mark(x,3.367f,.799f,.248f);
      shopName(m,"HANGAR9",2,x,2.983f,.804f,2.18f,.224f,0xfaf9f2,.09f,false);
      if (fine) for (float dx : {-1.28f,0.f,1.28f}) {
        m.st = frame;
        m.cyl({x+dx,2.59f,.39f},{x+dx,2.72f,.39f},.069f,.061f,8);
        m.st = S(0xffefcf,M_PLAIN,.55f,.57f);
        m.cyl({x+dx,2.58f,.39f},{x+dx,2.595f,.39f},.056f,.056f,8);
      }
      m.st = frame;
      m.box({x,y+.065f,.163f},{(half-door)*.5f,.065f,.048f});
    }
    m.st = frame;
    for (float v : {y+.041f,2.29f}) m.box({c,v,.167f},{door,.041f,.048f});
    m.box({c+.467f,y+1.03f,.247f},{.021f,.267f,.029f});
    for (float v : {.806f,1.258f}) m.box({c+.467f,y+v,.199f},{.019f,.021f,.055f});
    if (fine) {
      mark(c,y+1.696f,.155f,.195f);
      shopName(m,"HANGAR9",2,c,y+1.392f,.16f,.78f,.114f,0xfaf9f2,.09f,false);
    }
  }

  // Lilley's Corners. The two rows of dormers meet over the narrow diagonal
  // doorway. Wall 1 runs back towards the corner, wall 9 runs away from it.
  static void lilleyFront(MB m, int e, float w, float H, const TownLook &k, bool fine, float base) {
    const bool corner = e == 0, north = e == 1;
    const Finish brick = townMat(k,0x898782), stone = S(0xb3ada2,M_STONE,.83f),
                 charcoal = S(0x27272c,M_METAL,.56f), roof = S(0x33363b,M_ROOF,.86f),
                 silver = S(0xc8c8c3,M_METAL,.44f), cedar = S(0x79533f,M_PLAIN,.81f);
    const float c = w*.5f, eave = 6.68f;
    m.st = brick;
    flatWall(m,0,w,-.87f,H);
    // Mitres at either end of the chamfer, tan(half the change of bearing).
    const float a = corner ? .267f : north ? 0.f : .565f, b = corner ? .565f : north ? .267f : 0.f;
    auto band = [&](float y, float half, float out, Finish finish) {
      m.st = finish;
      m.bbox({-a*out,y-half,0},{w+b*out,y+half,out});
    };
    band(6.44f,.056f,.137f,brick);
    band(6.55f,.056f,.281f,stone);
    band(eave,.097f,.752f,charcoal);
    m.st = roof;
    m.quad({-.74f*a,eave,.74f},{w+.74f*b,eave,.74f},{w+.02f*b,H,.02f},{-.02f*a,H,.02f});
    for (float x : {0.f,w}) {
      if (x == 0 ? a > 0 : b > 0) continue;
      m.quad({x,eave,0},{x,eave,.74f},{x,H,0},{x,eave,0});
      m.quad({x,H,0},{x,eave,.74f},{x,eave,0},{x,H,0});
    }
    band(H-.03f,.072f,.104f,charcoal);
    const auto sash = [&](float x, float y, float hw, float hh, float z, bool light) {
      m.st = charcoal;
      m.box({x,y,z},{hw+.069f,hh+.064f,.05f});
      m.st = S(light ? 0xb2b4ac : 0x505560,M_METAL,.3f);
      flatWall(m,x-hw,x+hw,y-hh,y+hh,z+.056f);
      m.st = charcoal;
      m.box({x,y,z+.067f},{hw,.038f,.018f});
      if (fine) {
        for (int i : {-1,1}) {
          m.box({x+hw*i/3,y,z+.064f},{.009f,hh,.012f});
          m.box({x,y+hh*i*.52f,z+.064f},{hw,.01f,.012f});
        }
      }
    };
    const int bays = corner ? 1 : north ? 11 : 13;
    for (int i=0;i<bays;i++) {
      const float x = (i+.5f)*w/bays;
      sash(x,4.96f,corner ? .449f : .369f,.87f,.074f,corner || i%4 == 1);
      m.st = stone;
      m.box({x,3.99f,.078f},{.543f,.052f,.137f});
      if (corner || i%2 == 0) continue;
      // Project the paired roof planes past the cheeks of each dormer.
      m.st = charcoal;
      m.box({x,7.57f,.368f},{.584f,.854f,.361f});
      m.quad({x-.58f,8.4f,.728f},{x+.58f,8.4f,.728f},{x,8.77f,.728f},{x,8.77f,.728f});
      for (float d : {-1.f,1.f}) {
        const float u = x+.697f*d;
        m.quad({x,8.82f,.846f*d},{u,8.39f,.846f*d},{u,8.39f,-.846f*d},{x,8.82f,-.846f*d});
        strut(m,{x,8.82f,.846f},{u,8.39f,.846f},.096f,.094f);
      }
      sash(x,7.59f,.419f,.721f,.74f,false);
    }
    if (corner) {
      // A shallow hipped cap just above the inscription.
      m.st = S(0x44474d,M_ROOF,.86f);
      const vec3 peak{c,7.89f,.478f}, left{-.78f,eave,1.02f}, right{w+.81f,eave,1.02f};
      m.quad(left,right,peak,peak);
      m.quad({-2.23f,eave,-.16f},left,peak,peak);
      m.quad(right,{w+1.64f,eave,-.11f},peak,peak);
      m.st = charcoal;
      strut(m,left,right,.096f,.103f);
      strut(m,left,peak,.044f,.046f);
      strut(m,right,peak,.044f,.046f);
      m.st = stone;
      m.box({c,6.17f,.079f},{c,.277f,.077f});
      shopName(m,"LILLEY'S",2,c,6.247f,.169f,1.18f,.168f,0x292727,0,false);
      shopName(m,"CORNERS",2,c,6.036f,.17f,1.18f,.168f,0x292727,0,false);
      for (float d : {-1.f,1.f}) shopName(m,d<0 ? "18" : "67",2,c+d*.717f,6.162f,.171f,.193f,.168f,0x292727,0,false);
    } else if (fine) {
      for (float x : {north ? w-.135f : .135f, north ? w-9.31f : 13.61f}) {
        m.st = brick;
        for (int j=0;j<7;j++) m.box({x,3.982f+j*.38f,.036f},{.13f,.155f,.071f});
      }
    }

    // Green window panels and dark sign band. Keep the game's fictional
    // tenant names in place of the chain on the street.
    band(3.18f,.624f,.182f,silver);
    const auto fascia = [&](float l, float r, const char *name, unsigned colour) {
      m.st = S(colour,M_PLAIN,.71f);
      m.bbox({l,2.608f,.184f},{r,3.756f,.216f});
      shopName(m,name,2,(l+r)*.5f,3.18f,.225f,(r-l)*.82f,.574f,0xf5f2e9,.048f,false);
    };
    const auto pane = [&](float l, float r, float y, bool green, bool door) {
      const float x = .5f*(l+r), hw = (r-l)*.5f, top = 2.373f;
      if (door && fine) y = gTown.lift(xform(m.X,{x,0,.34f})) - base + .022f;
      m.st = silver;
      m.box({x,.5f*(top+y),.084f},{hw+.053f,.5f*(top-y)+.046f,.048f});
      if (fine) {
        const float u = (56+12)*25.2f+9.9f;
        m.st = S(0xffffff,M_SHOPWIN,.1f);
        m.quadUV({l,y,.141f},{r,y,.141f},{r,top,.141f},{l,top,.141f},{u-hw,y,u+hw,top});
      } else {
        m.st = S(0x344341,M_METAL,.28f);
        flatWall(m,l,r,y,top,.141f);
      }
      if (door) {
        m.st = silver;
        m.box({x,2.121f,.157f},{hw,.036f,.027f});
        m.box({x,y+.056f,.157f},{hw,.056f,.028f});
        m.box({r-.087f,1+y,.2f},{.017f,.232f,.034f});
      } else {
        if (green) {
          m.st = S(0x23603e,M_PLAIN,.7f);
          flatWall(m,x-hw*.62f,x+hw*.62f,y+.045f,top-.045f,.153f);
        }
        m.st = silver;
        for (float d : {-.64f,.64f}) m.box({x+hw*d,(top+y)*.5f,.164f},{.023f,(top-y)*.5f,.03f});
      }
    };
    if (corner) {
      fascia(-.054f,w+.119f,"TAX",0x216647);
      pane(c-.585f,c+.585f,0,false,true);
      return;
    }
    const float end = north ? w-6.24f : 6.24f;
    m.st = cedar;
    m.box({north ? w-3.12f : 3.12f,1.076f,.03f},{3.12f,1.5f,.045f});
    for (int i=0;i<2;i++) {
      const float x = (north ? w-6.24f : 0)+1.56f+i*3.12f;
      pane(x-1.295f,x+1.295f,.438f,true,false);
    }
    if (north) {
      fascia(end,w+.055f,"ACCOUNTANT",0x24252b);
      fascia(end-4,end,"TAX",0x215048);
      fascia(end-12,end-4,"TATTOO",0x28272a);
      fascia(0,end-12,"OFFICES",0x323134);
    } else {
      fascia(-.119f,end,"ACCOUNTANT",0x24252b);
      fascia(end,15,"TAX SERVICES",0x25252a);
      fascia(15,w-8,"MARKET",0x39434a);
      fascia(w-8,w,"TALBOT CASH",0x343039);
    }
    const float l = north ? 0 : 15, r = north ? end : w-8;
    const int count = north ? 4 : 2;
    for (int i=0;i<count;i++) {
      const float x = lerp(l,r,float(i)/count), dx = (r-l)/count;
      pane(x+.316f,x+1.366f,0,false,true);
      pane(x+1.61f,x+dx-.238f,.435f,false,false);
    }
    if (!north) {
      pane(w-7.72f,w-4.98f,.43f,false,false);
      pane(w-4.62f,w-3.37f,0,false,true);
      pane(w-3.f,w-.26f,.43f,false,false);
    }
  }

  // J. Allyn Taylor Building. The two doors on Dundas flank the banking hall
  // windows. The visitor centre uses the entrance nearest Wellington.
  static void taylorFront(MB m, float w, float H, const TownLook &k, bool fine, bool dundas) {
    const Finish brick = townMat(k,0x944f3c), stone = S(0xcabba6,M_STONE,.88f,0,.19f),
                 pale = S(0xe0d4bf,M_STONE,.81f,0,.18f), sash = S(0x302b2b,M_METAL,.54f),
                 cornice = S(0x383536,M_METAL,.62f), glass = S(0x666e77,M_METAL,.26f),
                 dark = S(0x35353b,M_METAL,.28f);
    const float c = w*.5f;
    m.st = brick;
    flatWall(m,0,w,5.33f,H+.65f);
    m.st = stone;
    flatWall(m,0,w,-.7f,5.37f);
    for (int i=0;i<13;i++) m.box({c,.235f+i*.391f,.008f},{c,.187f,.034f});
    for (float y : {5.18f,5.37f,15.58f,15.78f,17.85f,18.16f})
      m.box({c,y,.049f},{c+.036f,.102f,.165f});
    const auto pier = [&](float x, float medallion) {
      m.st = brick;
      if (fine) for (int j=0;j<24;j++) m.box({x,6.04f+j*.395f,.033f},{.262f,.181f,.073f});
      disc(m,medallion,16.72f,.301f,.086f,pale);
      disc(m,medallion,16.72f,.235f,.099f,stone);
      disc(m,medallion,16.72f,.11f,.112f,pale);
    };
    const auto bankingWindow = [&](float centre) {
      arch(m,centre,.61f,2.48f,3.68f,.077f,pale,false,10);
      arch(m,centre,.68f,1.987f,3.264f,.112f,sash,false,10);
      arch(m,centre,.81f,1.77f,3.01f,.128f,dark,false,10);
      m.st = sash;
      for (float d : {-.731f,.731f}) m.box({centre+d,1.91f,.137f},{.027f,1.1f,.03f});
      m.box({centre,2.976f,.14f},{.91f,.024f,.026f});
      if (fine) {
        // Radiating joints in the stone arch above each banking hall window.
        m.st = S(0x958974,M_STONE,.92f);
        for (int j=1;j<10;j++) {
          const float a = j*PI/10;
          const auto ray = [&](float r) {return vec3{centre+r*cosf(a),3.05f+r*sinf(a),.085f};};
          strip(m,ray(1.01f),ray(1.227f),{0,0,1},.016f);
        }
      }
      m.st = pale;
      m.box({centre,4.19f,.117f},{.148f,.237f,.076f});
    };
    const auto upper = [&](float x, float a, bool pediment) {
      for (int row=0;row<4;row++) {
        const float y = 5.41f+3.48f*row, b = row ? 1.67f : 2.031f;
        m.st = pale;
        m.box({x,y+.5f*b,.051f},{a+.197f,b*.5f+.18f,.069f});
        m.st = sash;
        flatWall(m,x-a-.061f,x+a+.061f,y-.03f,y+b+.046f,.127f);
        m.st = glass;
        flatWall(m,x-a,x+a,y,y+b,.139f);
        m.st = sash;
        m.box({x,y+.71f*b,.146f},{a,.033f,.013f});
        m.box({x,y+.36f*b,.147f},{.023f,b*.36f,.012f});
        m.st = stone;
        m.box({x,y-.08f,.088f},{a+.24f,.086f,.145f});
        if (row) continue;
        if (pediment) {
          m.quad({x-.97f,7.98f,.158f},{x+.97f,7.98f,.158f},{x,8.413f,.158f},{x,8.413f,.158f});
          for (float d : {-1.f,1.f}) strut(m,{x,8.44f,.187f},{x+d*.985f,7.99f,.187f},.09f,.213f);
          m.box({x,7.92f,.126f},{.98f,.085f,.17f});
        }
        m.st = sash;
        m.box({x,5.93f,.213f},{a,.029f,.029f});
        if (fine) for (int i=-6;i<=6;i++) m.box({x+i*a/6,5.67f,.211f},{.012f,.269f,.016f});
      }
    };
    for (float s : {-1.f,1.f}) pier(c+s*(c-.27f),c+s*(c-.581f));
    if (dundas) for (float s : {-1.f,1.f}) {
      pier(c+s*3.07f,c+s*2.72f);
      const float door = s<0 ? k.num("seatx",1.78f) : w-2;
      m.st = pale;
      m.box({door,2.21f,.077f},{1.159f,2.254f,.075f});
      m.st = sash;
      flatWall(m,door-.771f,door+.771f,-.1f,2.36f,.164f);
      flatWall(m,door-.941f,door+.941f,3.37f,4.18f,.169f);
      m.st = dark;
      for (float d : {-.36f,.36f}) flatWall(m,door+d-.301f,door+d+.301f,.16f,2.23f,.182f);
      m.st = stone;
      for (float y : {2.44f,2.83f,3.27f,4.34f}) m.box({door,y,.131f},{1.21f,.087f,.159f});
      if (fine) {
        for (int j=-9;j<=9;j++) m.box({door+j*.098f,3.78f,.182f},{.011f,.407f,.015f});
        for (float d : {-.09f,.09f}) m.box({door+d,1.09f,.209f},{.022f,.16f,.023f});
      }
      if (s>0) shopName(m,"267  OFFICES  267",1,door,2.63f,.17f,1.54f,.156f,0x413835,0,false);
      else {
        disc(m,door,3.57f,.386f,.228f,stone);
        disc(m,door,3.57f,.306f,.248f,S(0x425760,M_METAL,.46f));
        shopName(m,"267",1,door,2.63f,.17f,.51f,.16f,0x413835,0,false);
      }
      bankingWindow(c+s*1.421f);
      upper(door,.435f,false);
      upper(c+s*1.245f,.557f,true);
    } else {
      // Nine bays along Wellington, with square end windows and seven arches.
      const float step = (w-3.94f)/8;
      for (int i=-4;i<=4;i++) {
        const float x = c+i*step;
        upper(x,.54f,false);
        if (i>-4 && i<4) bankingWindow(x);
        else {
          m.st = pale;
          m.box({x,2.31f,.066f},{1.04f,1.64f,.081f});
          m.st = dark;
          flatWall(m,x-.865f,x+.865f,.81f,3.72f,.158f);
          m.st = sash;
          m.box({x,2.94f,.168f},{.87f,.032f,.02f});
        }
        if (i<4) {
          const float mid = x+step*.5f;
          if (i==-4 || i==3) pier(mid,mid);
          else disc(m,mid,16.72f,.283f,.084f,pale);
        }
      }
    }
    m.st = cornice;
    m.box({c,H-.51f,.13f},{c+.12f,.31f,.24f});
    m.box({c,H-.06f,.21f},{c+.49f,.115f,.47f});
    for (int i=0;i<(dundas?32:74);i++) m.box({(i+.5f)*w/(dundas?32:74),H-.32f,.391f},{.078f,.19f,.176f});
    m.st = stone;
    m.box({c,H+.633f,-.085f},{c+.047f,.102f,.174f});
    m.box({c,H+.52f,.093f},{.26f,.381f,.086f});
    disc(m,c,H+.87f,.26f,.133f,stone);
  }
  void trustsFront(MB m, float w, float base, bool fine) {
    const float c = w*.5f, step = .34f;
    const Finish stone = S(0xcfc3b0,M_STONE,.85f,0,.27f), pale = S(0xe3d8c6,M_STONE,.8f,0,.13f),
                 sash = S(0x60554c,M_METAL,.51f), pane = S(0x2f3034,M_METAL,.26f),
                 oak = S(0x503328,M_WOOD,.68f), iron = S(0x29282b,M_METAL,.53f);
    m.st = stone;
    flatWall(m,0,w,-.75f,8.89f);
    auto block = [&](vec3 l,vec3 r) {
      m.bbox(l,r);
      if (fine) hold(m,l,r,SF_CONCRETE,false);
    };
    block({1.32f,-.82f,0},{w-1.32f,step,1.68f});
    porchSteps(m,base,fine,c,1.67f,1.68f,step);
    for (float x : {.88f,w-.88f}) {
      block({x-.88f,-.77f,0},{x+.88f,8.96f,1.46f});
      m.st = pale;
      m.box({x,8.79f,.82f},{.96f,.12f,.76f});
      m.st = stone;
    }
    for (int j=-3;j<=3;j+=2)
      porticoShaft(m,c+j*w*.116f,step,8.89f,.99f,.53f,pale,true,fine);
    for (int j=-1;j<=1;j++) for (int upper=0;upper<2;upper++) {
      if (!j && !upper) continue;
      const float x = c+j*w*.22f, y = upper ? (j ? 6.47f : 6.65f) : 2.74f;
      const float a = j ? .81f : .6f, b = upper ? (j ? .98f : .8f) : 1.31f;
      m.st = sash;
      m.box({x,y,.023f},{a,b,.047f});
      m.st = pane;
      for (float d : {-1.f,1.f}) {
        const float p = x+d*a*.5f;
        flatWall(m,p-a*.45f,p+a*.45f,y-b+.05f,y+b-.06f,.077f);
      }
      m.st = sash;
      for (float h : {y,y-.58f*b}) m.box({x,h,.092f},{a,.019f,.014f});
      m.st = pale;
      m.box({x,y-b-.04f,.062f},{a+.07f,.061f,.116f});
    }
    for (int i=0;i<4;i++) {
      const float dx = 1.37f-i*.119f;
      m.st = i%2 ? stone : pale;
      m.box({c,2.46f-.076f*i,.036f+i*.021f},{dx,2.39f-.076f*i,.108f});
    }
    m.st = oak;
    flatWall(m,c-.94f,c+.94f,step,4.2f,.228f);
    m.st = pane;
    flatWall(m,c-.88f,c+.88f,3.33f,4.11f,.247f);
    for (float x : {c-.46f,c+.46f}) {
      flatWall(m,x-.29f,x+.29f,.77f,3.03f,.249f);
      m.st = S(0xb1935a,M_METAL,.4f);
      m.box({lerp(x,c,.78f),1.59f,.284f},{.023f,.23f,.04f});
      m.st = pane;
    }
    shopName(m,"353",0,c,3.72f,.26f,.66f,.26f,0xb6a281,0,false);
    m.st = stone;
    block({0,8.88f,0},{w,12.84f,1.47f});
    m.st = pale;
    for (float y : {8.96f,9.38f,10.45f,11.44f,11.64f,12.84f})
      m.box({c,y,.78f},{c+.07f,.079f,y==11.64f ? 1.15f : .86f});
    for (float x : {1.06f,w-1.06f}) {
      disc(m,x,9.93f,.36f,1.49f,stone);
      disc(m,x,9.93f,.286f,1.518f,pale);
    }
    shopName(m,"LONDON & WESTERN TRUSTS",1,c,9.91f,1.503f,w*.744f,.59f,0x765a45,0,false);
    if (!fine) return;
    m.st = pale;
    for (int i=0;i<25;i++) m.box({(i+.5f)*w/25,11.13f,1.65f},{.161f,.232f,.216f});
    for (int i=0;i<114;i++) m.box({(i+.5f)*w/114,10.69f,1.54f},{.046f,.11f,.073f});
    m.st = S(0x73958a,M_METAL,.58f);
    m.box({c,11.747f,1.78f},{c+.13f,.026f,.181f});
    m.st = iron;
    for (float d : {-1.f,1.f}) {
      const float x = c+d*1.67f;
      for (float h : {.61f,1.25f})
        m.cyl({x,h,1.58f},{x+d*4.61f,h,1.58f},.027f,.027f,6);
      for (int i=0;i<28;i++) m.box({x+d*i*.17f,.79f,1.58f},{.012f,.46f,.012f});
    }
  }
  // Western Engineering. The broad glass corner above the south entrance
  // turns onto Western Road without the dark band between the two labs.
  void chakmaWall(MB &m, float w, float H, bool upper, bool west, bool fine, int seed, float base) {
    const Finish bronze = S(0x493334, M_METAL, .52f), copper = S(0x82493a, M_METAL, .56f),
        edge = S(0x282226, M_METAL, .46f), stone = S(0xbcb4a7, M_STONE, .82f, 0, 1);
    auto panel = [&](float l, float r, float b, float t, float d, Finish f) {
      m.st = f;
      m.box({(l+r)*.5f,(b+t)*.5f,d*.5f},{(r-l)*.5f,(t-b)*.5f,d*.5f});
    };
    const float bay = w / (west ? 17.f : 5.f);
    if (upper) {
      glassWall(m,0,w,0,H,0,5,0,H*.5f,seed%60);
      panel(0,w,0,.48f,.25f,bronze);
      panel(0,w,.48f,1.17f,.15f,copper);
      panel(0,w,H-.27f,H+.8f,.24f,bronze);
      panel(0,w,H+.8f,H+.88f,.28f,edge);
      const float l = west ? 0 : bay*1.25f, r = west ? 14*bay : w;
      panel(l,r,H*.5f-.41f,H*.5f+.53f,.14f,edge);
      const int n = west ? 14 : 4;
      for (int i=0; i<=n; ++i) {
        const float x = l+(r-l)*i/n;
        panel(std::max(0.f,x-.46f),std::min(w,x+.46f),.07f,H+.77f,.43f,bronze);
        if (fine && i<n) {
          const float a = x+.46f, b = x+(r-l)/n-.46f;
          panel(a,b,H-.51f,H-.27f,.17f,edge);
          for (int j=1; j<4; ++j) {
            const float v = a+(b-a)*j/4;
            panel(v-.022f,v+.022f,1.16f,H-.51f,.045f,edge);
          }
        }
      }
      if (fine) {
        const float a = west ? r : 0, b = west ? w : l;
        panel(a,b,H*.5f-.045f,H*.5f+.045f,.08f,edge);
        const int panes = (int)roundf((b-a)/1.6f);
        for (int j=1; j<panes; ++j) {
          const float x = a+j*(b-a)/panes;
          panel(x-.033f,x+.033f,1.16f,H-.27f,.078f,edge);
        }
      }
      return;
    }
    glassWall(m,0,w,0,H,0,1,0,H,seed%60);
    if (west) {
      panel(0,w-bay,3.72f,H,.12f,stone);
      for (int i=0; i<16; ++i) {
        const float x = i*bay;
        if (i==4 || i>=14) panel(x,x+bay,0,H,.22f,stone);
        panel(x,x+.54f,0,H,.39f,stone);
        if (!fine || i==4 || i>=14) continue;
        panel(x+.54f,x+bay,3.62f,3.73f,.15f,edge);
        panel(x+.54f,x+bay,0,.32f,.15f,stone);
        for (int j=1; j<=3; ++j) {
          const float v = x+.54f+(bay-.54f)*j/4;
          panel(v-.04f,v+.04f,.31f,3.62f,.09f,edge);
        }
      }
      if (fine) {
        // Western Road drops over a metre from the north end to this door.
        const float door = w-bay*.5f;
        const float sill = gTown.lift(xform(m.X,{door,0,.28f}))-base+.018f;
        if (sill<0) glassWall(m,w-bay,w,sill-.1f,0,.024f,1,0,H,seed%60);
        flatsDoor(m,door,0x34383a,seed,.082f,false,sill);
      }
    } else {
      panel(2*bay,w,0,H,.21f,stone);
      panel(0,2*bay,3.45f,3.62f,.11f,edge);
      for (int i=1; i<=4; ++i) panel(i*bay*.5f-.07f,i*bay*.5f+.07f,0,H,.18f,edge);
    }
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
      if (k.has("chakma") && (e == 2 || e == 3) && (h.y0 <= 0 || k.is("facade", "piers"))) {
        chakmaWall(m,w,H,h.y0 > 0,e == 3,fine,h.seed,h.base);
        return;
      }
      if (k.has("villageink") && e == (int)k.num("seatwall",3)) {
        villageShops(m,h,w,H,fine);
        return;
      }
      if (k.has("uniquefood") && e == (int)k.num("seatwall",3)) {
        uniqueFood(m,h,w,H,fine);
        return;
      }
      if (k.has("lilley") && (e == 0 || e == 1 || e == 9)) {
        lilleyFront(m,e,w,H,k,fine,h.base);
        return;
      }
      if (k.has("taylor") && (e == 4 || e == 5)) {
        taylorFront(m,w,H,k,fine,e == 4);
        return;
      }
      if (k.has("trusts") && w > 15 && facesBearing(r,70)) {
        trustsFront(m,w,h.base,fine);
        return;
      }
      if (k.has("craftfarmacy") && (e == 0 || e == 9)) {
        craftFarmacy(m, h, k, e, w, H, fine);
        return;
      }
      if (k.has("colborne") && k.is("facade","grid") && (e == 0 || e == 8)) {
        colborneHall(m, h, k, e, w, H, fine);
        return;
      }
      if (k.has("colborne") && h.y0 > 13 && H > 1) {
        m.st = S(0x313b43,M_METAL,.43f);
        flatWall(m,0,w,0,H);
        m.st = S(0xd3c6a1,M_BRICK,.86f);
        for (float x : {.17f,w-.17f}) m.box({x,H*.5f,.04f},{.17f,H*.5f,.053f});
        m.st = S(0xbcb69e,M_METAL,.51f);
        for (int i=1;i<6;i++)
          m.box({lerp(.32f,w-.32f,i/6.f),H*.5f,.03f},{.019f,H*.5f,.018f});
        m.box({w*.5f,.2f,.084f},{w*.5f,.2f,.096f});
        m.box({w*.5f,H-.32f,.03f},{w*.5f,.023f,.022f});
        return;
      }
      if (k.has("byron") && h.y0 == 0 && e == (int)k.num("seatwall", -1) && w > 14) {
        byronBranch(m, h, k, w, H, fine);
        return;
      }
      if (k.has("lambeth") && k.is("facade", "grid") && e >= 21 && e <= 23 && h.y0 == 0) {
        lambethBranch(m, h, k, e, w, H, fine);
        return;
      }
      if (k.has("banting") && h.y0 == 0) {
        bantingWall(m, e, w, H, h.base, fine);
        return;
      }
      if (k.has("eldon") && h.y0 == 0 && w > 13) {
        eldonWall(m, w, H, h.base, e == 2, fine);
        return;
      }
      if (k.has("idlewyld") && h.y0 == 0 && e >= 10 && e <= 20) {
        m.st = townMat(k, wall);
        flatWall(m, 0, w, -.52f, H);
        if (e == 10) idlewyldFront(m, w, H, h.base, fine);
        return;
      }
      if (k.has("lions")) {
        eastLionsWall(m, w, H, h.y0, e, fine);
        return;
      }
      if (k.has("catclinic") && e == 3) {
        catHospital(m, w, H, h.base, fine);
        return;
      }
      if (k.has("mcintosh")) {
        mcintoshWall(m, w, H, h.base, w > 3.5f && w < 4 && facesBearing(r, 192), fine);
        return;
      }
      if (k.has("lodge") && facesBearing(r, 121) && w > 20 && h.y0 == 0) {
        grosvenorFront(m, w, H, h.base, fine);
        return;
      }
      if (k.has("clippers") && facesBearing(r, 70) && w > 5 && w < 6) {
        clippersFront(m, w, H, h.base, fine);
        return;
      }
      if (k.has("savoy") && h.y0 == 0 && facesBearing(r, 223)) {
        if (H > 6 && w > 10) {
          savoyHall(m, w, H, h.base, fine);
          return;
        }
        if (w > 7 && w < 10) {
          savoyWing(m, w, H, w > 8, fine);
          return;
        }
      }
      if (k.has("cedar")) {
        bungalowWall(m, w, H, h.base, e, fine);
        return;
      }
      if (k.has("castle") && facesBearing(r, 277) && w > 11 && w < 13) {
        m.st = townMat(k, wall);
        flatWall(m, 0, w, -.45f, H + par);
        merlons(m, w, H + par, .32f);
        storybookGate(m, h.base, fine);
        return;
      }
      if (k.has("wells") && h.y0 == 0 && w > 9 && facesBearing(r, 255)) {
        wellsFront(m, w, H, h.base, fine);
        return;
      }
      if (k.has("firehall") && facesBearing(r, 340) && (!k.is("firehall", "wing") || w > 58)) {
        fireHallFront(m, k, w, H, h.base, fine);
        if (!k.is("firehall", "apron")) return;
      }
      if (k.has("pump")) {
        pumpWall(m, k, w, H, r, fine, wall);
        return;
      }
      if (k.has("stoney") && h.y0 == 0 && w < 4.3f && (facesBearing(r, 282) || facesBearing(r, 194))) {
        if (k.is("stoney", "fold")) stoneyWindows(m, h, e, w, H, fine);
        else {
          m.st = townMat(k, wall);
          flatWall(m, 0, w, -.4f, H, -.04f);
        }
        return;
      }
      if (k.has("alumni") && h.y0 > 0 && w > 14 && (facesBearing(r, 257) || facesBearing(r, 305))) {
        // The ribs on the sloping red canopy project just past its fascia.
        m.st = S(0x623e36, M_METAL, .66f);
        flatWall(m, 0, w, 0, H);
        m.st = S(0x392f2e, M_METAL, .56f);
        m.box({w * .5f, .067f, .021f}, {w * .5f, .074f, .072f});
        m.box({w * .5f, H - .032f, .022f}, {w * .5f, .059f, .097f});
        for (int j = 0; j < 4; ++j) {
          const float x = lerp(.18f, w - .18f, j / 3.f);
          m.box({x, H + .104f, -2.63f}, {.098f, .14f, 2.82f});
          m.box({x, H - .033f, .104f}, {.114f, .16f, .104f});
        }
        return;
      }
      if (k.has("alumni") && H > 10 && w > 7 && (facesBearing(r, 281) || facesBearing(r, 302))) {
        alumniEntry(m, w, H, fine, facesBearing(r, 302));
        return;
      }
      if (k.has("hoist")) {
        hoistWall(m, w, H, fine);
        return;
      }
      if (k.is("archaeology", "doors") && w > 4 && facesBearing(r, 353)) {
        archaeologyEntry(m, w, H, h.base, fine);
        return;
      }
      if (k.is("archaeology", "panels") && facesBearing(r, 353) && w > 6) {
        const int count = std::max(1, (int)roundf(w / 2.51f));
        m.st = S(0x393130, M_METAL, .65f);
        flatWall(m, 0, w, 0, H, .014f);
        m.st = S(0x594c45, M_METAL, .79f, 0, .25f);
        for (int j = 0; j < count; ++j)
          m.bbox({w * j / count + .018f, .012f, .02f}, {w * (j + 1) / count - .018f, H - .14f, .066f}, 16);
        m.st = S(0x443a39, M_METAL, .56f);
        m.box({w * .5f, H - .079f, .033f}, {w * .5f, .084f, .067f});
      }
      if (k.has("cronyn") && facesBearing(r, 356)) cronynEntry(m, w, H, par, fine);
      if (k.is("citycentre", "office")) {
        centreWall(m, w, H, h.floors, (h.seed + e) % 60);
        return;
      }
      if (k.is("dominion", "wing") || (k.has("dominion") && w > 12 && facesBearing(r, 71))) {
        dominionWall(m, k, w, H, fine);
        return;
      }
      if (k.has("dufferin") && h.y0 <= 0 && H > 20 && w > 14 && facesBearing(r, 341)) {
        dufferinWall(m, w, H, par, h.base, fine);
        return;
      }
      if (k.has("baptist") && (h.y0 > 0 || facesBearing(r, 81))) {
        baptistWall(m, k, w, H, fine);
        return;
      }
      if (k.has("museum") && facesBearing(r, 71)) {
        if (h.y0 <= 0 && w > 30) {
          museumWall(m, w, H, H < 4, h.seed % 60, fine);
          return;
        }
        if (w > 12 && (fabsf(h.y0 - 6.8f) < .02f || fabsf(h.y0 - 3.8f) < .02f))
          galleryRoof(m, w, h.y0 < 4, fine);
      }
      if (k.has("cityhall")) {
        cityHallWall(m, k, w, H, h.seed % 60, fine);
        return;
      }
      if (k.has("aeolian") && H > 12) {
        aeolianWall(m, w, H, k.is("aeolian", "tower"), facesBearing(r, 340), fine);
        return;
      }
      if (k.has("remnant") && w > 2) {
        congregationalTower(m, k, w, H, h.y0, fine);
        return;
      }
      if (k.is("garage", "tires") && H > 4 && w > 8 && (facesBearing(r, 159) || facesBearing(r, 69))) {
        tireShop(m, w, H, w > 24, facesBearing(r, 159), fine);
        return;
      }
      if (front && k.is("library", "landon") && w > 12 && H > 4.3f) {
        landonLibrary(m, w, H, fine);
        return;
      }
      if (front && k.is("library", "central") && w > 24 && H > 12) {
        centralLibrary(m, w, H, fine, h.seed);
        return;
      }
      if (front && k.is("cinema", "hyland") && w > 20) {
        hylandFront(m, w, H, fine);
        return;
      }
      if (k.has("inn") && facesBearing(r, 338.5f) && w > (k.is("inn", "bay") ? 3.f : 14.f)) {
        m.st = townMat(k, wall);
        flatWall(m, 0, w, 0, H);
        innWall(m, k, w, H, fine);
        return;
      }
      if (k.is("facade", "belfry") && H > 20 && w > 6) {
        // Middlesex College. Three tall openings under each dial, and
        // the corner buttresses continue above the parapet as pinnacles.
        const float x = w * .5f, y = H - f * .5f;
        const Finish stone = townMat(k, wall), edge = S(0xb2a995, M_STONE, .84f, 0, .52f), shade = S(0x24272a, M_PLAIN, .91f);
        m.st = stone;
        flatWall(m, 0, w, 0, H);
        for (float a : {1.28f, w - 1.28f}) {
          m.st = stone;
          m.bbox({a - .79f, 0, 0}, {a + .79f, H + .37f, .41f}, 16);
          m.bbox({a - .98f, 0, 0}, {a + .98f, y - 5.42f, .73f}, 16);
          m.st = edge;
          for (float b : {y - 5.42f, y - 1.25f, H})
            m.box({a, b, .23f}, {.86f, .095f, b < y - 5 ? .56f : .26f});
        }
        m.st = edge;
        m.box({x, H + .36f, .02f}, {x + .13f, .12f, .22f});
        const vec3 foot{.73f, H + .18f, -.73f};
        pinnacle(m.X, foot, .69f, 5.9f, stone, edge);
        if (fine) for (int j = 0; j < 5; ++j) {
          const vec3 a = foot + vec3{0, 2 + .79f * j, 0};
          const float r = .88f - .14f * j;
          m.st = edge;
          m.cyl(a, a + vec3{0, .16f, 0}, r, r, 8);
        }
        arch(m, x, y - 1.96f, 4.11f, 5.28f, .05f, edge);
        arch(m, x, y - 1.96f, 3.65f, 4.88f, .09f, stone);
        for (int j = -1; j <= 1; ++j) {
          const float a = x + 1.14f * j;
          arch(m, a, y - 8.62f, 1.09f, 6.99f, .12f, edge);
          arch(m, a, y - 8.47f, .88f, 6.65f, .15f, shade);
          if (fine) {
            // Stone jambs return into the shadow inside the bells' openings.
            m.st = edge;
            for (float dx : {-.489f, .489f})
              m.box({a + dx, y - 5.47f, .19f}, {.054f, 3.06f, .115f});
            m.box({a, y - 8.57f, .22f}, {.58f, .105f, .15f});
            m.st = S(0x555044, M_METAL, .6f);
            for (float b : {y - 7.64f, y - 3.98f})
              m.box({a, b, .17f}, {.44f, .042f, .025f});
          }
          m.st = shade;
          flatWall(m, a - .44f, a + .44f, y - 13, y - 10, .05f);
          if (fine) {
            m.st = edge;
            for (int l = 0; l < 12; ++l) flatWall(m, a - .44f, a + .44f, y - 13 + l * .25f, y - 12.93f + l * .25f, .08f);
          }
        }
      } else if (k.has("college")) {
        m.st = townMat(k, wall);
        flatWall(m, 0, w, 0, H);
        const bool east = facesBearing(r, 101);
        collegeWall(m, w, H, k, east, fine);
        if (east && (k.is("college", "tower") || (w > 10 && w < 11))) {
          m.st = S(0xaca79c, M_STONE, .84f, 0, .62f);
          const auto path = [&](int i, float dx) {
            const float x = w * .5f + dx, z = 1.9f + 1.18f * i;
            const vec3 p = o + r * x + cross(r, vec3{0, 1, 0}) * z;
            return vec3{x, gTown.lift(p) - h.base + .045f, z};
          };
          for (int i = 0; i < 6; i++)
            m.quad(path(i, -2.32f), path(i + 1, -2.32f), path(i + 1, 2.32f), path(i, 2.32f));
        }
      } else if (entry) gableDoor(m, k, w, H, wall, h.seed + e, fine, sill(w * .5f, .37f));
      else townSkin(m, w, bays ? H - 2 * f : H, G, bays ? floors - 2 : floors, k, wall, h.seed + e, fine, h.y0 <= 0 && h.kind != TB_STORE && door < 0, front);
      if (!entry && h.y0 <= 0 && k.has("plinth")) {
        const float z = std::max(out_(k), k.num("pd", 0)) + .08f;
        m.st = S(k.ink("plinth", trim), M_STONE, .7f);
        m.bbox({-z, 0, 0}, {w + z, 1.04f, z}, 16);
        if (fine) m.bbox({-z, 1.04f, 0}, {w + z, 1.17f, z + .05f}, 16 | 8);
      }
      if (const float dial = k.num("dial", 0); (entry || k.is("facade", "belfry") || (front && !k.has("gabledoor"))) && dial > 0 && w > dial) {
        const float x = w * .5f, y = entry ? H + par + dial * .35f : H - f * .5f, r = dial * .5f, z = std::max(out_(k), k.num("pd", 0)) + (k.is("facade", "belfry") ? .19f : .06f);
        if (k.has("roofsign")) {  // Market Tower at Richmond and Dundas
          const float d = k.num("pd", .33f);
          for (int i = 0; i < 3; ++i) {
            const float y0 = H - f * i;
            m.st = S(0xb6a88f, M_STONE, .85f, 0, .7f);
            m.bbox({-d, y0 - .51f, 0}, {w + d, y0 + .58f, d + .05f}, 16);
            m.st = S(0x847b6a, M_STONE, .8f);
            m.bbox({-d - .12f, y0 + .45f, 0}, {w + d + .12f, y0 + .60f, d + .19f}, 16 | 8);
          }
          m.st = S(0x393934, M_METAL, .5f);
          for (float u : {x - 1.65f, x + 1.65f}) m.box({u, H + .95f, z}, {.049f, .44f, .045f});
          shopName(m, k.get("roofsign"), 10, x, H + 1.25f, z + .07f, w * .73f, 1.22f, 0x292932, 0, false);
        }
        const Finish dark = S(0x262723, M_METAL, .5f);
        disc(m, x, y, r, z, dark, 24);
        disc(m, x, y, r * .93f, z + .04f, S(0xf4f0de, M_PLAIN, .55f, .12f), 24);
        m.st = dark;
        const vec3 c{x, y, z + .09f}, n{0, 0, 1};
        if (fine && k.has("lantern")) {
          disc(m, x, y, .64f * r, z + .05f, dark, 32);
          disc(m, x, y, .60f * r, z + .06f, S(0xe2dfd7, M_PLAIN, .55f), 32);
          m.st = dark;
          romanHours(m, c, .93f * r);
        } else if (fine) for (int j = 0; j < 12; j++) {
          const vec3 d{r * cosf(j * TAU / 12), r * sinf(j * TAU / 12), 0};
          strip(m, c + d * .7f, c + d * .88f, n, r * (j % 3 ? .045f : .08f));
          if (k.is("facade", "belfry")) strip(m, c + d * .44f, c + d * .7f, n, r * .019f);
        }
        clockHands(m, c + n * .02f, r * .54f, r * .75f, r * .1f);
        disc(m, x, y, .07f * r, c.z + .05f, dark, 10);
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
            if (k.has("hangar") && e == 0 && fabsf(x - k.num("seatx", 0)) < 7.6f) continue;
            flatsDoor(m, x, 0x393939, h.seed + j, .16f, false, sill(x, .16f));
          }
      }
      if (k.has("hangar") && e == 0 && w > 51) hangarShop(m,h,k.num("seatx",0),fine);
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
      if (peak > 0 && !(k.has("olp") && w > 34)) {  // the skin goes on above the roof, lowest in the middle of each side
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
          merlons(m, w, H + par, k.has("castle") ? .32f : .9f);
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
    if (k.is("citycentre", "plant")) {
      const TownBox q = townBox(h.p, 0);
      MB m = mb();
      m.X = mAt({q.c.x, Y + H, q.c.y}, 0);
      m.st = S(0x545b5d, M_METAL, .45f);
      m.cyl({0, 0, 0}, {0, 12, 0}, .22f, .074f, 6);
      if (fine) for (float x : {-1.f, 1.f}) {
        strut(m, {x * .62f, 0, 0}, {x * .18f, 9.5f, 0}, .069f, .043f);
        strut(m, {x * 4.7f, 0, 0}, {0, 8.5f, 0}, .028f, .028f);
        m.box({x * .87f, 6.24f + x * .54f, 0}, {.23f, .67f, .18f});
      }
    }
    if (const float mast = k.num("mast", 0); mast > 2) {
      const TownBox q = townBox(h.p, 0);
      MB m = mb();
      m.X = mAt({q.c.x, Y + H, q.c.y}, k.is("dominion", "attic") ? 1.24f : -.42f);
      roofFlag(m, mast);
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
      if (k.has("colborne")) {
        const vec3 c{q.c.x,Y+H,q.c.y};
        m.ball(c,{1.32f,.87f,1.32f},20,12);
        m.cyl(c,t+vec3{0,1.27f,0},.067f,.038f,8);
      } else if (k.is("spire", "copper")) {
        // A low octagonal lantern, then the narrower ribbed spire at Middlesex.
        const float r = std::min(q.a, q.b) * .78f;
        const vec3 base{q.c.x, Y + H, q.c.y}, shoulder = base + vec3{0, up * .25f, 0};
        m.cyl(base, shoulder, r, r, 8);
        m.cyl(shoulder, t, r, .062f, 8);
        m.cyl(t, t + vec3{0, .91f, 0}, .077f, .041f, 6);
        if (fine) {
          m.st = S(0x303d3e, M_METAL, .62f);
          for (int i = 0; i < 5; i++) {
            const vec3 a = base + vec3{0, up * .055f * i, 0};
            m.cyl(a, a + vec3{0, .19f, 0}, r + .033f, r + .033f, 8);
          }
          m.st = S(0x789184, M_METAL, .56f);
          for (int i = 0; i < 8; i++) {
            const vec3 d{r * cosf(i * TAU / 8), 0, r * sinf(i * TAU / 8)};
            strut(m, base + d, shoulder + d, .13f, .13f);
            strut(m, shoulder + d, t, .093f, .093f);
          }
        }
      } else for (size_t i = 0; i < h.p.size(); i++) {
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
        if (k.has("castle") && r > .55f) {
          m.cyl(q - vec3{0, .54f, 0}, q - vec3{0, .43f, 0}, r, r * 1.16f, 18);
          m.cyl(q - vec3{0, .43f, 0}, q, r * 1.16f, r * 1.16f, 18);
        }
        m.st = S(k.ink("roofcol", 0x4a4e50), M_ROOF, .9f);
        m.cyl(q, q + vec3{0, r * 2.2f, 0}, r * 1.1f, .05f, 14, false);
      }
      if (fine && c[i + 3] < 3) solid(SOL_CYL, {p.x, 0, p.z}, {r, 0, r}, 0, 0, q.y, q.y, SF_BRICK);
    }
  }
  // Talbot Street. Alternate red and buff bricks above the three lights
  // and repeat the pattern over the porch and on the stair towers.
  static void talbotArch(MB &m, float x, float y, float w, float high, float z, float rim, Finish stone, bool fine) {
    const Finish red = S(0x833c29, M_BRICK, .91f), glass = S(0x303538, M_METAL, .38f);
    arch(m, x, y - .1f, w + .21f, high + .24f, z, stone);
    arch(m, x, y, w, high, z + .02f, glass);
    const float spring = y + high - .87f * w, r = w + .1f;
    const int n = fine ? 11 : 5;
    for (int side : {-1, 1}) {
      const auto at = [&](float radius, int i) {
        const float a = acosf(w * .5f / radius) * i / n;
        return vec3{x + side * (radius * cosf(a) - w * .5f), spring + radius * sinf(a), z + .04f};
      };
      for (int i = 0; i < n; ++i) {
        m.st = i % 2 ? red : stone;
        const int j = side > 0 ? i : i + 1;
        m.quad(at(r, j), at(r + rim, j), at(r + rim, j + side), at(r, j + side));
      }
    }
    if (!fine) return;
    m.st = stone;
    for (float h = y + .97f; h < spring; h += 1.14f)
      flatWall(m, x - w * .5f, x + w * .5f, h, h + .035f, z + .05f);
    m.box({x, y - .1f, z}, {w * .5f + .17f, .085f, .115f});
  }
  void talbotFront(MB &m, float b, float outer, float eave, float peak, Finish brick, Finish stone, Finish roof, bool fine) {
    const Finish band = S(0x783728, M_BRICK, .88f), door = S(0x161a1d, M_WOOD, .78f);
    m.st = band;
    for (float y : {7.95f, 8.17f, 13.61f, 13.85f}) {
      const float reach = b * clampf((peak - y - .1f) / (peak - eave), 0, 1);
      flatWall(m, b - reach, b + reach, y, y + .093f, .035f);
    }
    for (float side : {-1.f, 1.f}) {
      m.st = stone;
      strip(m, {b - side * .078f, peak + .077f, .18f}, {b + side * (b + .25f), eave - .25f, .18f}, {0, 0, 1}, .31f);
      for (float d : {3.f, 7.5f}) {
        m.st = brick;
        m.box({b + side * d, 8.f - (d > 7 ? 2.f : 0), .075f}, {.27f, d > 7 ? 6.f : 8.f, .12f});
      }
      const float x = b + side * 4.95f;
      talbotArch(m, x, 9.42f, 1.29f, 5.5f, .09f, .31f, stone, fine);
      if (fine) {
        disc(m, x, 14.06f, .39f, .166f, stone);
        disc(m, x, 14.06f, .31f, .18f, door);
        talbotArch(m, x, .43f, .57f, 1.59f, .1f, .12f, stone, false);
      }
    }
    talbotArch(m, b, 8.85f, 3.36f, 7.57f, .08f, .42f, stone, fine);
    if (fine) {
      // Three lancets below the circular light with a six-pointed star.
      for (int i = -1; i <= 1; ++i) {
        const float x = b + 1.1f * i;
        arch(m, x, 8.92f, 1.17f, 4.9f, .16f, stone);
        arch(m, x, 8.92f, 1.04f, 4.8f, .18f, S(0x424546, M_METAL, .34f));
        m.st = stone;
        for (float y : {9.68f, 10.84f, 12.02f, 12.65f}) flatWall(m, x - .52f, x + .52f, y, y + .048f, .19f);
      }
      disc(m, b, 14.8f, 1.16f, .21f, stone, 32);
      disc(m, b, 14.8f, 1.085f, .225f, S(0x494847, M_METAL, .33f), 32);
      const auto point = [&](int i) { return vec3{b + 1.08f * sinf(i * PI / 3), 14.8f + 1.08f * cosf(i * PI / 3), .243f}; };
      m.st = stone;
      for (int i = 0; i < 6; ++i) strip(m, point(i), point(i + 2), {0, 0, 1}, .058f);
    }
    // Projecting porch. The ordinary church door cut goes through this too.
    m.st = brick;
    m.bbox({b - 3.35f, 0, 0}, {b + 3.35f, 5.55f, .36f}, 16);
    m.quad({b - 3.35f, 5.55f, .36f}, {b + 3.35f, 5.55f, .36f}, {b, 9.04f, .36f}, {b, 9.04f, .36f});
    talbotArch(m, b, .36f, 4.03f, 6.48f, .39f, .38f, stone, fine);
    m.st = door;
    flatWall(m, b - 2, b + 2, .38f, 3.57f, .47f);
    m.st = stone;
    flatWall(m, b - 2.09f, b + 2.09f, 3.57f, 3.72f, .49f);
    for (float d : {-1.f, 1.f}) {
      m.st = stone;
      strip(m, {b - d * .083f, 9.186f, .44f}, {b + d * 3.55f, 5.42f, .44f}, {0, 0, 1}, .34f);
      const vec3 a{b, 9.15f, .43f}, v{b + d * 3.56f, 5.47f, .43f}, back{0, 0, -.5f};
      m.st = roof;
      if (d > 0) m.quad(a, v, v + back, a + back);
      else m.quad(v, a, a + back, v + back);
      if (fine) {
        disc(m, b + d * .84f, 4.62f, .79f, .48f, stone);
        disc(m, b + d * .84f, 4.62f, .71f, .49f, door);
        for (int j = 0; j < 6; ++j)
          disc(m, b + d * .84f + .42f * cosf(j * TAU / 6), 4.62f + .42f * sinf(j * TAU / 6), .18f, .505f, S(0x414748, M_METAL, .45f), 9);
      }
    }
    // Chamfered corners return into the existing side walls.
    for (float s : {-1.f, 1.f}) {
      const float x = b + s * (b + outer) * .5f, span = (outer - b) * .5f;
      if (span < 1.7f) continue;
      const vec3 p[] = {{x - span, 0, .03f}, {x - span + 1.22f, 0, .53f}, {x + span - 1.22f, 0, .53f}, {x + span, 0, .03f},
                        {x + span, 0, -3.14f}, {x - span, 0, -3.14f}, {x - span, 0, .03f}};
      for (int j = 0; j < 6; ++j) {
        const vec3 a = p[j], d = p[j + 1] - a;
        const float w = len(d);
        MB q = on(m.X, a, norm(cross(d, vec3{0, 1, 0})));
        q.st = brick;
        flatWall(q, 0, w, 0, 9.82f);
        q.st = band;
        for (float y : {5.26f, 5.47f}) flatWall(q, 0, w, y, y + .1f, .043f);
        if (j < 3) talbotArch(q, w * .5f, 5.83f, j == 1 ? 1.19f : .64f, 3.26f, .075f, .19f, stone, fine);
        if (j == 1) {
          arch(q, w * .5f, 0, 1.91f, 3.63f, .09f, stone, false);
          arch(q, w * .5f, 0, 1.68f, 3.4f, .115f, door, false);
          q.st = stone;
          flatWall(q, w * .5f - .83f, w * .5f + .83f, 2.36f, 2.48f, .14f);
        }
        q.st = stone;
        q.box({w * .5f, 9.79f, .06f}, {w * .5f + .04f, .12f, .13f});
        m.st = roof;
        const auto cap = [&](vec3 v) { return vec3{lerp(v.x, x, .52f), 12.34f, lerp(v.z, -1.31f, .52f)}; };
        const vec3 center{x, 12.34f, -1.31f};
        m.quad(cap(a), cap(a + d), center, center);
        const vec3 up{0, 9.86f, 0};
        m.quad(a + up, a + d + up, cap(a + d), cap(a));
      }
      if (fine) lumpSolid(m.X, {x - span + .55f, 0, -.4f}, {x + span - .55f, 9.8f, .57f});
    }
  }
  // Wellington at Grey. The three tall windows face Wellington and the
  // entrance is under a flat canopy in the first bay on Grey.
  static void wellingtonGable(MB &m, float b, float eave, float rise, Finish trim, bool fine) {
    const Finish frame = S(0x413b34, M_METAL, .52f), teal = S(0x173334, M_METAL, .33f);
    for (int i = -1; i <= 1; ++i) {
      const float x = b + i * 2.48f, y = i ? 3.2f : 2.86f, w = i ? .91f : 1.93f, h = i ? 4.61f : 6.48f;
      arch(m, x, y, w, h, .038f, frame);
      arch(m, x, y + .06f, w - .14f, h - .18f, .057f, i ? teal : S(0x211e1f, M_METAL, .28f));
      if (fine) {
        m.st = frame;
        flatWall(m, x - .48f, x + .48f, .34f, 2.03f, .042f);
        m.st = teal;
        flatWall(m, x - .4f, x + .4f, .42f, 1.95f, .062f);
        m.st = frame;
        for (float t = y + .73f; t < y + h - .85f * w; t += 1.66f)
          flatWall(m, x - w * .5f, x + w * .5f, t, t + .07f, .082f);
        m.st = trim;
        m.box({x, y - .04f, .06f}, {w * .5f + .07f, .074f, .12f});
        m.box({x, .32f, .06f}, {.52f, .065f, .104f});
      }
    }
    const float top = eave + rise;
    m.st = trim;
    for (float s : {-1.f, 1.f}) {
      strip(m, {b - .08f * s, top + .07f, .19f}, {b + (b + .4f) * s, eave - .4f * rise / b, .19f}, {0, 0, 1}, .34f);
      m.box({b + (b - .21f) * s, eave * .5f, .065f}, {.195f, eave * .5f, .18f});
    }
    const float crossbar = top - 2.24f;
    for (float s : {-1.f, 1.f}) {
      const vec3 a{b, top, .11f}, p{b, crossbar, .11f}, q{b + s * 2.24f * b / rise, crossbar, .11f};
      s > 0 ? m.quad(p, q, a, a) : m.quad(q, p, a, a);
      strip(m, {b, crossbar, .17f}, {b + s * 1.04f * b / rise, top - 1.05f, .17f}, {0, 0, 1}, .085f);
    }
    m.box({b, crossbar, .12f}, {b * 2.2f / rise, .105f, .12f});
    m.box({b, top - 1.51f, .13f}, {.113f, 1.34f, .13f});
  }
  void greyStreet(MB &m, float base, float w, int n, bool entry, Finish trim, bool fine) {
    const Finish metal = S(0x332c26, M_METAL, .49f), glass = S(0x1d3239, M_METAL, .28f);
    const float pitch = w / n;
    for (int i = 0; i < n; ++i) {
      const float x = pitch * (i + .5f);
      if (!i && entry) {
        m.st = metal;
        flatWall(m, x - 2, x + 2, .24f, 4.08f, .045f);
        m.st = glass;
        for (float s : {-1.f, 1.f}) {
          flatWall(m, x + s * 1.48f - .39f, x + s * 1.48f + .39f, .54f, 2.8f, .068f);
          flatWall(m, x + s - .92f, x + s + .92f, 2.93f, 4.06f, .068f);
        }
        m.st = trim;
        m.box({x, 4.21f, 1.04f}, {pitch * .5f + .09f, .23f, 1.15f});
        if (fine) lumpSolid(m.X, {-.09f, 3.98f, 0}, {pitch + .09f, 4.44f, 2.19f});
      } else {
        m.st = metal;
        flatWall(m, x - .72f, x + .72f, 2.56f, 4.98f, .045f);
        m.st = glass;
        flatWall(m, x - .63f, x + .63f, 2.65f, 4.89f, .062f);
        m.st = trim;
        flatWall(m, x - .71f, x + .71f, 3.12f, 3.19f, .083f);
        m.box({x, 2.51f, .075f}, {.81f, .08f, .116f});
      }
    }
    m.st = trim;
    m.box({w * .5f, 5.52f, .145f}, {w * .5f + .16f, .138f, .24f});
    if (entry && fine) {
      // Paving down to Grey Street follows the slope of the lawn.
      const auto walk = [&](int j, float offset) {
        const float x = pitch * .5f + offset, z = 1.48f + .79f * j;
        return vec3{x, gTown.lift(xform(m.X, {x, 0, z})) - base + .034f, z};
      };
      m.st = S(0xb4ac9e, M_STONE, .9f);
      for (int j = 0; j < 8; ++j)
        m.quad(walk(j, -1.51f), walk(j + 1, -1.51f), walk(j + 1, 1.51f), walk(j, 1.51f));
      // Chimney at the back of the nave.
      m.st = S(0x856248, M_BRICK, .9f);
      m.box({w - 4, 7.4f, -1.42f}, {.37f, 2.05f, .39f});
      m.st = trim;
      m.box({w - 4, 9.42f, -1.42f}, {.45f, .12f, .46f});
    }
  }
  // church: aisles along the outline, a nave with a pitched roof through the middle.
  //   nave (half width) eave rise aisle (heights) tran tw (transept: how far forward of the middle, half width) apse roofcol tracery
  //   tower front | right | left | twin | part (over the door) | none, ts (half width) th (height) crown pin | spire | pyramid | battlement, sh (height of spire) crowncol clock rose fleche
  //   paired: two lights per bay and a buttress between bays. slate: colour of the stripes across the roof
  // Holy Trinity on King Edward. Use the five mapped octagonal drums as
  // the centres of the curved copper roofs. Keep the pack's solids above.
  void trinityDome(const TownHouse &h, bool fine, bool drum) {
    if (fine) townSolid(h, CURB + h.y0, CURB + h.H);
    if (!drum) return;
    const float H = h.H - h.y0, scale = H / 1.8f;
    const Finish brick = S(0x794033, M_BRICK, .87f, 0, .6f), glass = S(0x32252a, M_METAL, .32f),
                 copper = S(0x7ba69e, M_METAL, .59f, 0, .18f), edge = S(0x496960, M_METAL, .72f);
    townWalls(h, [&](MB m, float w, int, vec3, vec3) {
      m.st = brick;
      flatWall(m, 0, w, h.y0 - .07f, h.H);
      arch(m, w * .5f, h.y0 + H * .12f, w * .46f, H * .73f, .034f, glass, false);
      if (!fine) return;
      m.st = S(0x594139, M_WOOD, .74f);
      for (float f : {.35f, .58f})
        m.box({w * .5f, h.y0 + H * f, .052f}, {w * .23f, .02f, .018f});
      m.box({w * .5f, h.y0 + H * .46f, .054f}, {.018f, H * .34f, .02f});
    });
    MB m = mb();
    const vec2 c = townBox(h.p, 0).c;
    m.X = mTrans({c.x, CURB + h.H, c.y});
    // Heights and radii of the eaves, bell, lantern and cap.
    const vec2 rings[] = {{-.08f,1.09f},{0,1.19f},{.09f,1.13f},{.32f,1.15f},{.58f,1.09f},
                          {.79f,.92f},{.98f,.63f},{1.17f,.48f},{1.26f,.52f},{1.31f,.45f},
                          {1.93f,.45f},{2.02f,.57f},{2.14f,.47f},{2.34f,.43f},{2.55f,.23f},{2.7f,.1f}};
    for (size_t i = 1; i < sizeof(rings) / sizeof(*rings); ++i) {
      const vec2 a = rings[i-1] * scale, b = rings[i] * scale;
      m.st = i == 10 ? S(0x756663, M_METAL, .42f) : i == 1 || i == 8 || i == 11 ? edge : copper;
      m.cyl({0,a.x,0}, {0,b.x,0}, a.y, b.y, 8, false);
    }
    if (fine) {
      m.st = copper;
      for (int i = 0; i < 8; i++) {
        const float a = TAU * i / 8, x = .45f * scale * cosf(a), z = .45f * scale * sinf(a);
        m.cyl({x,1.29f*scale,z}, {x,1.96f*scale,z}, .037f*scale, .037f*scale, 5, false);
      }
    }
    m.st = S(0xc6a34a, M_METAL, .39f);
    m.ball({0, 2.78f * scale, 0}, vec3{.176f,.176f,.176f} * scale, 10, 7);
    m.X = m.X * mTrans({0, 2.84f * scale, 0}) * mYaw(1.45f);
    const float g = sqrtf(scale);
    m.box({0,.56f*g,0}, {.035f*g,.6f*g,.033f*g});
    m.box({0,.99f*g,0}, {.155f*g,.035f*g,.035f*g});
    m.box({0,.799f*g,0}, {.329f*g,.036f*g,.036f*g});
    strut(m, vec3{-.184f,.56f,0} * g, vec3{.184f,.4f,0} * g, .062f*g, .062f*g);
  }
  static void trinityLight(MB &m, float x, float y, float w, float h, Finish border, bool fine) {
    arch(m, x, y - .088f, w + .38f, h + .31f, .042f, border, false, 9);
    const Finish dark = S(0x372623, M_WOOD, .68f);
    arch(m, x, y, w + .125f, h + .063f, .069f, dark, false, 9);
    arch(m, x, y, w, h, .088f, S(0x30292a, M_METAL, .31f), false, 9);
    if (!fine) return;
    m.st = S(0x97877b, M_STONE, .82f);
    m.box({x, y - .04f, .087f}, {w * .5f + .23f, .077f, .098f});
    m.box({x, y + h + .14f, .105f}, {.071f, .21f, .059f});
    m.st = dark;
    for (int j = 1; j < 5; ++j)
      m.box({x, y + (h - w * .5f) * j / 4, .104f}, {w * .5f, .021f, .017f});
    m.box({x, y + h * .5f, .103f}, {.022f, h * .5f, .017f});
    if (w > 1.3f)
      for (float d : {-.25f, .25f})
        m.box({x + d * w, y + h * .48f, .103f}, {.018f, h * .48f, .017f});
  }
  void trinityEntry(MB &m, float b, float eave, float rise, Finish brick, Finish trim, float door, bool fine) {
    const Finish edge = S(0x653630, M_BRICK, .82f, 0, .7f);
    for (float d : {-1.f, 1.f}) {
      trinityLight(m, b + d * b * .684f, 1.43f, 1.025f, eave - 2.48f, trim, fine);
      m.st = edge;
      m.box({b + d * (b - .117f), eave * .5f, .05f}, {.12f, eave * .5f, .134f});
      // Flat parapets in front of the two small drums.
      const float cap = eave + rise * 2.43f / b;
      m.st = brick;
      m.box({b + d * (b - 1.21f), (cap + eave) * .5f - .045f, -.53f}, {1.22f, (cap - eave) * .5f + .05f, .554f});
      m.st = edge;
      m.box({b + d * (b - 1.19f), cap, .041f}, {1.25f, .09f, .151f});
      strut(m, {b, eave + rise, .046f}, {b + d * b, eave, .046f}, .186f, .16f);
    }
    trinityLight(m, b, .48f, door, 5.93f, trim, fine);
    arch(m, b, 6.91f, .93f, 1.21f, .056f, edge, false);
    arch(m, b, 7.02f, .72f, .97f, .077f, trim, false);
    m.st = S(0x734425, M_WOOD, .69f);
    m.box({b, 1.663f, .135f}, {door * .5f, 1.185f, .033f});
    m.st = S(0x50433c, M_METAL, .56f);
    m.box({b, 3.027f, .61f}, {door * .63f, .079f, .624f});
    for (float d : {-1.f, 1.f}) {
      m.st = brick;
      m.box({b + d * 2.88f, .35f, .366f}, {1.19f, .31f, .409f});
      m.st = S(0x302826, M_METAL, .5f);
      const vec3 start{b + d * 2.12f, 1.435f, .765f}, end{start.x, 1.027f, 1.534f};
      strut(m, {start.x, start.y, .014f}, start, .065f, .065f);
      strut(m, start, end, .064f, .064f);
      if (fine) for (int i = 0; i <= 5; ++i) {
        const vec3 p = lerp(start, end, .2f * i);
        strut(m, {p.x, .14f, p.z}, p, .034f, .034f);
      }
    }
  }
  // St James Westminster, Askin Street. The lower windows come in pairs.
  // The public way into the nave is beside them, opposite the spire.
  void askinEntry(MB &m, float x, float w, float base, Finish stone, bool fine) {
    const Finish oak = S(0x99562c, M_WOOD, .69f), iron = S(0x292629, M_METAL, .47f);
    arch(m, x, 0, w + 1.21f, 5.6f, .06f, stone);
    arch(m, x, 0, w + .84f, 5.31f, .09f, iron);
    arch(m, x, 0, w + .68f, 5.19f, .12f, stone);
    arch(m, x, 0, w + .16f, 4.84f, .16f, leaded());
    m.st = oak;
    flatWall(m, x - w * .5f, x + w * .5f, .28f, 2.93f, .19f);
    if (!fine) return;
    m.st = iron;
    flatWall(m, x - .024f, x + .024f, .46f, 2.92f, .205f);
    for (float d : {-.22f, .22f}) m.box({x + d, 1.58f, .22f}, {.026f, .18f, .032f});
    disc(m, x, 3.75f, .49f, .221f, stone);
    for (int i = 0; i < 3; ++i)
      disc(m, x + .195f * sinf(i * TAU / 3), 3.73f + .195f * cosf(i * TAU / 3), .214f, .235f, leaded());
    m.st = stone;
    m.box({x, 2.98f, .18f}, {w * .5f + .13f, .064f, .09f});
    askinSteps(m, x, w, base, fine);
  }
  void askinSteps(MB &m, float x, float w, float base, bool fine) {
    const Finish iron = S(0x292629, M_METAL, .47f);
    m.st = S(0x9c9589, M_STONE, .83f);
    const float half = w * .5f + .77f;
    const vec3 a{x - half, -.52f, 0}, b{x + half, Church::FL, 1.15f};
    m.bbox(a, b);
    hold(m, a, b, SF_CONCRETE, false);
    const vec2 foot = porchSteps(m, base + CURB, fine, x, half, b.z, b.y);
    m.st = iron;
    for (float d : {-1.f, 1.f}) {
      const float u = x + d * (half - .12f);
      const vec3 start{u, b.y + .91f, b.z - .16f}, end{u, foot.y + .91f, foot.x - .12f};
      m.cyl(start, end, .039f, .039f, 6);
      m.cyl({u, start.y, .06f}, start, .039f, .039f, 6);
      for (vec3 p : {start, end}) m.cyl(p, p - vec3{0, .94f, 0}, .036f, .036f, 6);
    }
  }
  void askinGable(MB &m, float c, float peak, float eave, Finish brick, Finish stone, bool fine) {
    const Finish slate = S(0x42434a, M_ROOF, .87f), blue = S(0x233f6a, M_METAL, .58f);
    for (float d : {-1.f, 1.f}) {
      m.st = slate;
      strip(m, {c, peak + .12f, .32f}, {c + d * (c + .17f), eave - .07f, .32f}, {0, 0, 1}, .25f);
      const float u = c + d * 4.15f;
      m.st = brick;
      m.bbox({u - .42f, -.18f, -.24f}, {u + .42f, 15.62f, .77f}, 4);
      if (fine) lumpSolid(m.X, {u - .42f, 0, 0}, {u + .42f, 15.62f, .77f});
      pinnacle(m.X, {u, 15.57f, .26f}, .46f, 4.77f, brick, stone);
      m.st = stone;
      m.box({u, 15.51f, .26f}, {.5f, .094f, .56f});
      m.box({u, 20.47f, .26f}, {.047f, .4f, .047f});
      m.box({u, 20.59f, .26f}, {.22f, .045f, .047f});
    }
    arch(m, c, 6.39f, 6.39f, 9.27f, .06f, brick);
    arch(m, c, 6.45f, 6.05f, 8.9f, .11f, stone);
    for (int j = 0; j < 4; ++j) {
      const float u = c + (j - 1.5f) * 1.47f;
      arch(m, u, 6.59f, 1.34f, 6.27f, .163f, leaded());
      arch(m, u, 1.8f, 1.42f, 3.72f, .059f, stone);
      arch(m, u, 1.89f, 1.14f, 3.34f, .11f, S(0x716961, M_METAL, .58f));
      if (!fine) continue;
      m.st = S(0x959696, M_METAL, .65f);
      for (float v : {7.78f, 8.93f, 10.08f, 11.23f}) flatWall(m, u - .67f, u + .67f, v, v + .051f, .19f);
      for (float v = 2; v < 4.28f; v += .14f) flatWall(m, u - .56f, u + .56f, v, v + .045f, .13f);
    }
    disc(m, c, 13.42f, 1.58f, .19f, stone, 32);
    disc(m, c, 13.42f, 1.42f, .21f, leaded(), 32);
    for (float d : {-1.f, 1.f}) {
      disc(m, c + 1.69f * d, 12.51f, .41f, .21f, leaded());
      disc(m, c + 2.21f * d, 11.98f, .18f, .21f, leaded());
    }
    for (int j = -1; j <= 1; ++j) lancet(m, c + j * 1.1f, 15.77f, .63f, j ? 1.38f : 2.39f, stone, fine);
    m.st = stone;
    for (float y : {1.72f, 6.38f}) m.box({c, y, .16f}, {3.72f, .11f, .27f});
    m.st = blue;
    m.box({c, 5.89f, .17f}, {2.27f, .325f, .087f});
    m.box({c, 1.01f, .17f}, {2.29f, .56f, .07f});
    if (fine) shopName(m, "Saint James Westminster", 8, c, 5.89f, .269f, 4.18f, .273f, 0xf4f1e6, 0, false);
  }
  static void askinBelfry(MB &m, float c, float top, Finish stone, bool fine) {
    for (float dx : {-.83f, .83f}) {
      const float x = c + dx;
      arch(m, x, top - 9.29f, 1.72f, 8.16f, .06f, stone);
      arch(m, x, top - 9.1f, 1.38f, 7.68f, .12f, S(0x403d3b, M_PLAIN, .89f));
      if (fine) {
        m.st = S(0xc6bda6, M_WOOD, .82f);
        for (float y = top - 9; y < top - 2.49f; y += .276f) flatWall(m, x - .67f, x + .67f, y, y + .19f, .16f);
      }
    }
    for (int i = -1; i <= 1; ++i) lancet(m, c + i * 1.15f, 6.31f, .75f, 3.71f, stone, fine);
    m.st = stone;
    for (float y : {5.91f, top - 9.4f, top - .2f}) m.box({c, y, .13f}, {c + .08f, .095f, .19f});
  }
  // Wesley-Knox on Askin. Alternating buff and red brick above the
  // windows, quatrefoils on the gable and round lights in the tower.
  void wesleyWall(MB m, float c, float th, float base, float doorOffset, float doorWidth, bool fine, int side = 0) {
    const Finish red = S(0x773f33, M_PLAIN, .88f), stone = S(0x776f65, M_STONE, .91f),
                 sash = S(0xb9b6aa, M_PLAIN, .75f), pane = S(0x263040, M_METAL, .44f),
                 doorwood = S(0x363639, M_WOOD, .83f), iron = S(0x241e1e, M_METAL, .62f);
    auto fan = [&](float x, float y, float w) {
      if (!fine) return;
      // The three narrow lights on the tower are only 1.31 m apart.
      // Give each a short arch of its own, leaving buff brick between.
      const float radius = w * .5f, depth = std::min(.42f, w * .264f);
      const int count = w < 1 ? 11 : 19;
      for (int i = 0; i < count; ++i) {
        const float t = (i + .5f) * PI / count;
        const vec3 v{cosf(t), sinf(t), 0}, p{x, y, .055f};
        strip(m, p + v * radius, p + v * (radius + depth), {0, 0, 1}, .56f * PI * (radius + depth * .5f) / count);
      }
    };
    auto light = [&](float x, float y, float w, float h, int top) {
      m.st = red;
      if (top != 1) fan(x, y + h - w * .5f, w);
      arch(m, x, y, w, h, .071f, top ? sash : stone, false);
      arch(m, x, y + .08f, w - .17f, h - .19f, .091f, pane, false);
      m.st = stone;
      m.box({x, y, .139f}, {w * .5f + .104f, .112f, .165f});
      if (!fine) return;
      const float u = y + h - w * .52f;
      if (top) {
        disc(m, x, u, w * .48f, .103f, sash);
        if (top == 1) disc(m, x, u, w * .373f, .115f, pane);
        else {
          for (float s : {-1.f, 1.f}) {
            disc(m, x + s * .185f * w, u, .202f * w, .115f, pane);
            disc(m, x, u + s * .185f * w, .202f * w, .115f, pane);
          }
        }
        m.st = sash;
        for (int i = 0; i < 12; ++i) {
          const auto at = [&](int j) { return vec3{x + .45f * w * cosf(j * PI / 12), u - .87f * w + .45f * w * sinf(j * PI / 12), .118f}; };
          strip(m, at(i), at(i + 1), {0, 0, 1}, .083f);
        }
      }
      m.st = iron;
      for (float v = y + .94f; v < u - (top ? .83f * w : 0); v += .94f)
        flatWall(m, x - w * .44f, x + w * .44f, v, v + .055f, .122f);
    };
    m.st = red;
    if (th > 0) {
      for (float y : {3.42f, 7.88f, 10.62f, 14.91f})
        for (float dy : {0.f, .31f}) flatWall(m, 0, 2 * c, y + dy, y + dy + .098f, .032f);
      for (int i = -1; i <= 1; ++i) light(c + i * 1.31f, 8.11f, .79f, 2.78f, 0);
      for (float i : {-1.f, 1.f}) light(c + i * 1.16f, 12.64f, 1.52f, 5.02f, 1);
      m.st = stone;
      for (float y : {7.78f, 12.49f, th - 1.33f, th}) m.box({c, y, .067f}, {c + .09f, .113f, .143f});
      if (side) return;
    } else {
      for (float y : {2.22f, 3.48f, 5.4f, 10.66f, 13.38f}) {
        const float r = y > 12 ? 3.36f : 5.6f;
        for (float dy : {0.f, .33f}) flatWall(m, c - r, c + r, y + dy, y + dy + .083f, .032f);
      }
      for (float s : {-1.f, 1.f}) {
        for (int i = 0; i < 3; ++i) light(c + s * (1.63f + 1.37f * i), 2.48f, .72f, 1.81f, 0);
        light(c + s * 2.54f, 5.85f, 2.04f, 6.24f, 2);
      }
      m.st = red;
      fan(c, 13.65f, 2.78f);
      arch(m, c, 13.65f, 2.78f, 1.39f, .085f, sash, false);
      for (float x : {-.52f, .52f}) disc(m, c + x, 14.21f, .32f, .104f, pane);
      m.st = stone;
      m.box({c, 13.62f, .091f}, {1.51f, .08f, .12f});
      m.box({c, 4.15f, .162f}, {.42f, 4.15f, .221f});
    }
    const float x = th > 0 ? c : c - doorOffset;
    m.st = red;
    fan(x, 4.06f, 2.53f);
    arch(m, x, 0, 2.53f, 5.33f, .075f, stone, false);
    arch(m, x, 0, 2.23f, 5.1f, .096f, iron, false);
    arch(m, x, 2.84f, 2.03f, 2.12f, .12f, S(0x946a34, M_METAL, .42f), false);
    m.st = doorwood;
    flatWall(m, x - doorWidth * .5f, x + doorWidth * .5f, .3f, 2.84f, .163f);
    if (!fine) return;
    m.st = iron;
    for (float dx : {-.35f, .35f}) m.box({x + dx, 3.88f, .144f}, {.045f, 1.04f, .031f});
    m.box({x, 2.91f, .144f}, {1.04f, .088f, .043f});
    for (float dx : {-.16f, .16f}) m.box({x + dx, 1.65f, .192f}, {.03f, .215f, .026f});
    askinSteps(m, x, doorWidth, base, fine);
  }
  // Saint Mary, Lyle Street. A large pointed light over the nave,
  // two narrow ones beside it, and a second entrance under the bells.
  void maryFront(MB m, float c, float peak, float eave, float base, float doorWidth,
                 Finish wall, Finish trim, Finish slate, bool fine, bool tower = false, int side = 0) {
    const Finish glass = S(0x263340, M_METAL, .44f), sash = S(0xb8b9ac, M_PLAIN, .75f),
                 wood = S(0x2d2020, M_WOOD, .84f), shade = S(0x151419, M_PLAIN, .91f);
    auto sill = [&](float y, float half) {
      m.st = trim;
      m.box({c, y, .096f}, {half, .11f, .176f});
    };
    // Three circles of stonework, one over the other two.
    auto tracery = [&](float y, float r, float z) {
      if (!fine) return;
      for (int i = 0; i < 3; ++i) {
        const float a = i * TAU / 3, x = c + r * sinf(a), v = y + r * cosf(a);
        disc(m, x, v, r * .88f, z, sash, 16);
        disc(m, x, v, r * .75f, z + .012f, glass, 16);
      }
    };
    if (tower) {
      const float y = peak - 7.2f;
      sill(6.48f, c + .23f);
      sill(y - .92f, c + .19f);
      sill(peak - .45f, c + .11f);
      for (float v : {7.18f, 10.04f}) lancet(m, c, v, .62f, 1.54f, trim, fine);
      arch(m, c, y, 4.24f, 5.78f, .064f, trim);
      for (float s : {-1.f, 1.f}) arch(m, c + s * .9f, y + .34f, 1.56f, 4.5f, .094f, shade);
      if (fine) {
        m.st = trim;
        for (float v : {y + .49f, y + 2.19f}) m.box({c,v,.144f}, {1.75f,.067f,.087f});
        for (int j = -4; j <= 4; ++j) m.box({c + .4f * j, y + .28f, .148f}, {.062f,.28f,.079f});
        for (float v : {y - 1.62f, peak - 1.13f})
          for (int j = -4; j <= 4; ++j)
            arch(m, c + j * .47f, v, .34f, .47f, .085f, shade, false);
      }
      if (side) return;
    } else {
      sill(6.48f, c);
      arch(m, c, 6.53f, 4.48f, 7.49f, .06f, trim);
      arch(m, c, 6.68f, 3.66f, 6.58f, .116f, glass);
      tracery(11.14f, .81f, .14f);
      if (fine) {
        m.st = sash;
        for (int i = 0; i < 6; ++i) {
          const float x = c + (i - 2.5f) * .595f;
          arch(m, x, 6.72f, .596f, 3.06f, .147f, sash);
          arch(m, x, 6.78f, .506f, 2.81f, .159f, glass);
        }
      }
      for (float x : {c + 4.22f, c + 5.98f}) lancet(m, x, 1.52f, 1.24f, 3.28f, trim, fine, 0xb5b5ac);
      m.st = slate;
      for (float s : {-1.f, 1.f})
        strip(m, {c, peak + .12f, .33f}, {c + s * (c + .19f), eave - .12f, .33f}, {0, 0, 1}, .21f);
      m.box({c, peak + .49f, 0}, {.065f, .71f, .065f});
      m.box({c, peak + .79f, 0}, {.4f, .063f, .066f});
      pinnacle(m.X, {c * 2 - .43f, eave - .14f, 0}, .44f, 5.22f, wall, slate);
    }
    const float w = tower ? 2.54f : doorWidth;
    arch(m, c, 0, w + 1.55f, 6.17f, .072f, trim);
    arch(m, c, .17f, w + .62f, 5.43f, .11f, shade);
    arch(m, c, 2.83f, w, 2.36f, .143f, glass);
    tracery(3.74f, .49f, .156f);
    m.st = wood;
    flatWall(m, c - w * .5f, c + w * .5f, .16f, 2.83f, .175f);
    if (fine) {
      m.st = sash;
      m.box({c, 2.86f, .181f}, {.5f * w, .044f, .028f});
      m.box({c, 1.62f, .183f}, {.032f, 1.2f, .023f});
    }
    askinSteps(m, c, w, base, fine);
  }
  // Christ the King, Nelson Street. Octagonal drums, rounded caps and dark crosses.
  static void nelsonDome(MB m, vec3 centre, float r, float height, bool fine) {
    m.X = m.X * mTrans(centre);
    const Finish copper = S(0x91afac, M_METAL, .58f), lip = S(0xb2c9c4, M_METAL, .56f),
                 shade = S(0x515c5b, M_METAL, .63f), iron = S(0x363332, M_METAL, .58f);
    m.st = copper;
    m.cyl({0,0,0}, {0,height,0}, r, r, 8, false);
    const vec2 ring[] = {{0,1},{.07f,1.13f},{.17f,1.02f},{.36f,1.07f},{.52f,1.06f},
                         {.69f,.98f},{.86f,.66f},{1.04f,.4f},{1.08f,.37f},{1.63f,.37f},
                         {1.69f,.43f},{1.79f,.35f},{1.92f,.32f},{2.09f,.064f}};
    for (int i = 1; i < 14; ++i) {
      const vec2 a = ring[i-1] * r, b = ring[i] * r;
      m.st = (i == 1 || i == 10) ? lip : copper;
      m.cyl({0,height+a.x,0}, {0,height+b.x,0}, a.y, b.y, 8, false);
    }
    if (fine) {
      for (int j=0; j<8; ++j) {
        MB q = m;
        q.X = m.X * mYaw((j + .5f) * TAU / 8);
        const float bottom = height - 1.14f*r;
        if (r < 1) {
          q.st = lip;
          flatWall(q,-.239f,.239f,bottom,bottom+.75f,.933f*r);
          q.st = shade;
          flatWall(q,-.183f,.183f,bottom+.06f,bottom+.69f,.944f*r);
          q.st = copper;
          for (int i=1; i<=9; ++i) q.box({0,bottom+.066f*i+.06f,.96f*r},{.19f,.021f,.017f});
          continue;
        }
        arch(q, 0, bottom, .45f*r, 1.026f*r, .931f*r, lip, false);
        arch(q, 0, bottom+.04f*r, .37f*r, .94f*r, .946f*r, shade, false);
        q.st = copper;
        q.box({0,bottom+.49f*r,.96f*r}, {.014f*r,.45f*r,.016f});
        for (int i=1; i<4; ++i)
          q.box({0,bottom+i*.21f*r,.96f*r}, {.18f*r,.014f*r,.016f});
        arch(q, 0, height+1.12f*r, .113f*r, .44f*r, .352f*r, shade, false);
      }
    }
    const float g = sqrtf(r), y = height + 2.09f*r;
    m.st = copper;
    m.ball({0,y,0}, {.083f*g,.083f*g,.083f*g}, 8, 5);
    m.st = iron;
    m.box({0,y+.49f*g,0}, {.034f*g,.49f*g,.031f*g});
    m.box({0,y+.67f*g,0}, {.281f*g,.033f*g,.032f*g});
  }
  struct Church;
  void nelsonFront(MB m, const Church &C, float base, Finish brick, Finish trim, bool fine) {
    const float c = C.b, peak = C.eave + C.rise;
    const Finish rail = S(0x979491, M_METAL, .49f), oak = S(0x482b1d, M_WOOD, .76f);
    nelsonDome(m, {c,9.65f,-3.29f}, 1.94f, 3.52f, fine);
    for (float d : {-1.f,1.f}) {
      m.st = trim;
      strut(m, {c,peak+.045f,.164f}, {c+d*c,C.eave+.045f,.164f}, .151f, .16f);
      const float x = c + d * (c-.72f);
      m.st = brick;
      m.bbox({x-.79f,-.21f,-1.43f}, {x+.79f,9.06f,.141f}, 0);
      nelsonDome(m, {x,9.046f,-.636f}, .826f, 1.32f, fine);
      const float win = c + d*2.82f;
      arch(m,win,3.03f,.99f,3.92f,.065f,brick,false,10);
      arch(m,win,3.1f,.825f,3.69f,.082f,trim,false,10);
      arch(m,win,3.18f,.69f,3.53f,.102f,S(0x384052,M_METAL,.27f),false,10);
      if (fine) {
        m.st = trim;
        for (float y : {3.19f,4.95f,5.78f,6.36f}) m.box({win,y,.118f},{.38f,.038f,.017f});
      }
    }
    disc(m, c, 7.39f, .942f, .062f, trim);
    disc(m, c, 7.39f, .854f, .088f, S(0x364048, M_METAL, .33f));
    m.st = oak;
    flatWall(m, c-1.24f, c+1.24f, C.floor, C.floor+2.49f, .081f);
    // Blue and gold face of the half-round maroon canopy.
    m.st = S(0x483436, M_PLAIN, .84f);
    for (int i=0; i<16; ++i) {
      auto point = [&](int j,float z) { return vec3{c+1.81f*cosf(j*PI/16),4.44f+1.54f*sinf(j*PI/16),z}; };
      m.quad(point(i,0),point(i,2.16f),point(i+1,2.16f),point(i+1,0));
      m.quad(point(i+1,0),point(i+1,2.16f),point(i,2.16f),point(i,0));
      const vec3 p{c,4.44f,2.16f};
      m.st = S(0x253c68, M_PLAIN, .75f);
      m.quad(p,point(i,2.16f),point(i+1,2.16f),p);
      m.st = S(0x483436, M_PLAIN, .84f);
    }
    m.st = S(0xc9a553, M_METAL, .55f);
    m.box({c,4.38f,2.154f}, {1.81f,.077f,.025f});
    m.box({c,5.15f,2.167f}, {.035f,.38f,.018f});
    m.box({c,5.28f,2.167f}, {.215f,.035f,.018f});
    if (!fine) return;
    shopName(m,"Christ the King Ukrainian Catholic Church",0,c,4.619f,2.18f,3.27f,.127f,0xe4bf6a,0,false);
    m.st = S(0x9c9589, M_STONE, .82f);
    const vec3 lo{c-1.81f,-.42f,0}, hi{c+1.81f,C.floor,2.18f};
    m.bbox(lo,hi);
    hold(m,lo,hi,SF_CONCRETE,false);
    const vec2 foot = porchSteps(m, base + CURB, fine, c, 1.81f, hi.z, hi.y);
    m.st = rail;
    for (float d : {-1.f,1.f}) {
      const float x = c+d*1.71f;
      const vec3 a{x,C.floor+.97f,.04f}, b{x,a.y,hi.z}, end{x,foot.y+.97f,foot.x-.11f};
      strut(m,a,b,.05f,.05f);
      strut(m,b,end,.05f,.05f);
      for (int i=0; i<=12; ++i) {
        const vec3 p=lerp(a,b,i/12.f), q=lerp(b,end,i/12.f);
        strut(m,p,p-vec3{0,.98f,0},.023f,.023f);
        strut(m,q,q-vec3{0,1.08f,0},.024f,.024f);
      }
    }
  }
  // Trinity Church, Fanshawe Pioneer Village. The tall window faces the path.
  static void villageWindow(MB &m, float x, float w, float h, bool fine, bool centre = false) {
    const Finish frame = S(0x404940,M_METAL,.63f), paint = S(0xe4e3d5,M_PLAIN,.8f),
                 glass = S(centre ? 0x232c2e : 0x394446,M_METAL,.37f);
    const float y = 1.47f;
    arch(m,x,y-.07f,w+.32f,h+.33f,.06f,frame);
    arch(m,x,y-.07f,w+.29f,h+.29f,.067f,paint);
    arch(m,x,y,w+.065f,h+.09f,.078f,frame);
    arch(m,x,y+.025f,w,h,.093f,glass);
    if (!fine) return;
    m.st = paint;
    m.box({x,y-.044f,.092f},{w*.5f+.185f,.06f,.111f});
    m.box({x,y+h*.43f,.104f},{w*.5f,.021f,.013f});
    if (!centre) return;
    const float spring = y+h-w*.87f;
    m.box({x,spring,.104f},{w*.5f,.032f,.014f});
    m.box({x,(y+spring)*.5f,.102f},{.026f,(spring-y)*.5f,.013f});
    for (float d : {-1.f,1.f}) {
      const float u = x+d*w*.242f;
      arch(m,u,y,w*.48f,spring-y,.121f,paint);
      arch(m,u,y,w*.44f,spring-y-.084f,.134f,glass);
      m.st=paint;
      m.box({u,y+h*.43f,.144f},{w*.229f,.022f,.012f});
    }
    for (int i=-1;i<=1;++i) {
      const float u=x+i*w*.218f, v=spring+(i ? .213f : .539f)*w;
      disc(m,u,v,w*.20f,.122f,paint);
      disc(m,u,v,w*.176f,.139f,glass);
    }
  }
  static void villageBoards(MB &m, float w, float eave, float rise, bool fine) {
    m.st = S(0x433932,M_WOOD,.79f);
    flatWall(m,0,w,-.38f,.27f,.012f);
    m.st = S(0xe9e5d9,M_PLAIN,.82f);
    m.box({w*.5f,.324f,.03f},{w*.5f,.055f,.04f});
    if (!fine) return;
    const int n = (int)roundf(w/.341f);
    for (int j=0;j<=n;++j) {
      const float f = (float)j/n, top = eave + rise*(1-fabsf(f*2-1)) - .064f;
      m.box({f*w,(top+.35f)*.5f,.023f},{.027f,(top-.35f)*.5f,.023f});
    }
    if (rise>0)
      for (float x : {-.32f,w+.32f})
        strut(m,{x,eave-rise*.64f/w,.158f},{w*.5f,eave+rise,.158f},.125f,.095f);
  }
  void villageBelfry(const Church &c, Finish roof) {
    MB m = mb();
    m.X = c.T.X * mTrans({c.nx1-3.69f,0,-c.b+.23f});
    const Finish pale = S(0xe8e4db,M_PLAIN,.77f), iron = S(0x383335,M_METAL,.46f);
    // The open frame straddles the little cross gable over the side door.
    ridge(m.X*mYaw(PI/2),-1.02f,2.6f,0,1.38f,c.eave,1.77f,roof,pale,.23f);
    m.st = pale;
    m.bbox({-.88f,5.22f,-.88f},{.88f,7.47f,.88f},0);
    m.box({0,7.51f,0},{.93f,.078f,.93f});
    for (float d : {-.726f,.726f})
      for (float e : {-.726f,.726f})
        m.box({d,8.18f,e},{.071f,.65f,.071f});
    m.st = iron;
    m.box({0,8.67f,0},{.771f,.061f,.076f});
    m.cyl({0,7.87f,0},{0,8.07f,0},.437f,.29f,12);
    m.cyl({0,8.07f,0},{0,8.59f,0},.29f,.169f,12);
    m.ball({0,7.8f,0},{.078f,.118f,.078f},8,5);
    m.st = roof;
    m.box({0,8.82f,0},{1.06f,.084f,1.06f});
    for (int j=0;j<4;j++) {
      MB side=m;
      side.X=m.X*mYaw(PI*.5f*j);
      side.quad({-1.06f,8.9f,1.06f},{1.06f,8.9f,1.06f},{.61f,9.33f,.61f},{-.61f,9.33f,.61f});
      side.quad({-.61f,9.33f,.61f},{.61f,9.33f,.61f},{0,10.54f,0},{0,10.54f,0});
    }
  }
  void villageSide(MB m, const Church &c, float w, bool west, float base, bool fine) {
    villageBoards(m,w,c.eave,0,fine);
    for (int i=0;i<3;++i) {
      if (west && i!=1) continue;
      const float x= w*.5f + (i-1)*w*.282f;
      for (int j=-1;j<=1;++j) villageWindow(m,x+j*.94f,.69f,2.43f,fine);
      m.st=S(0xebe8de,M_PLAIN,.74f);
      m.box({x,1.42f,.101f},{1.48f,.064f,.13f});
    }
    if (!west) return;
    const float x=c.nx1-c.door[0].p.x;
    villageWindow(m,.72f,.46f,2.34f,fine);
    villageWindow(m,1.59f,.46f,2.34f,fine);
    // The entry stands a little proud of the wall, under the bell.
    const Finish paint=S(0xebe8de,M_PLAIN,.78f), green=S(0x3e5449,M_METAL,.59f);
    m.st=paint;
    for (float d : {-1.f,1.f})
      m.box({x+1.19f*d,c.eave*.5f,.393f},{.19f,c.eave*.5f,.397f});
    m.box({x,(c.eave+2.88f)*.5f,.402f},{1.f,(c.eave-2.88f)*.5f,.388f});
    arch(m,x,3.01f,2.f,2.3f,.807f,green);
    arch(m,x,3.01f,1.91f,2.19f,.83f,paint);
    arch(m,x,3.14f,1.72f,1.92f,.846f,S(0x637079,M_METAL,.37f));
    disc(m,x,4.29f,.42f,.87f,paint);
    m.st=S(0x604538,M_WOOD,.7f);
    flatWall(m,x-1,x+1,c.floor,c.floor+2.46f,.059f);
    if (!fine) return;
    m.st=green;
    strut(m,{x-1.12f,3.39f,.79f},{x-1.12f,3.39f,1.39f},.041f,.041f);
    m.cyl({x-1.12f,3.19f,1.39f},{x-1.12f,3.39f,1.39f},.23f,.065f,12);
    m.st=S(0x95795a,M_WOOD,.86f);
    const vec3 lo{x-1.34f,-.36f,0},hi{x+2.89f,c.floor,1.71f};
    m.bbox(lo,hi);
    hold(m,lo,hi,SF_WOOD,false);
    const vec2 end=porchSteps(m,base+CURB,fine,x,1.34f,hi.z,hi.y);
    // A second way onto the landing, alongside the steps. The solid
    // follows the wooden surface all the way down to the grass.
    const float left=x+1.34f, right=hi.x, toe=hi.z+4.86f, mid=(left+right)*.5f;
    const float foot=gTown.lift(xform(m.X,{mid,0,toe}))-base-CURB+.035f;
    const vec3 start{mid,foot,toe},finish{mid,c.floor,hi.z};
    const vec3 dir=xdir(m.X,{0,0,-1});
    m.quad({left,foot,toe},{right,foot,toe},{right,c.floor,hi.z},{left,c.floor,hi.z});
    solid(SOL_WEDGE,xform(m.X,(start+finish)*.5f),{(toe-hi.z)*.5f,0,(right-left)*.5f},
          atan2f(dir.z,dir.x),CURB+std::min(foot,c.floor)-.18f,CURB+foot,CURB+c.floor,SF_WOOD);
    for (float a : {left+.045f,right-.045f})
      strut(m,{a,foot,toe},{a,c.floor,hi.z},.091f,.154f);
    for (float d : {-1.f,1.f}) {
      const float a=x+d*1.27f;
      const vec3 p{a,c.floor+.92f,0},q{a,p.y,hi.z},r{a,end.y+.92f,end.x};
      if (d<0) strut(m,p,q,.076f,.076f);
      strut(m,q,r,.076f,.076f);
      for (int i=0;i<=7;i++) {
        const vec3 v=lerp(p,q,i/7.f),u=lerp(q,r,i/7.f);
        if (d<0) strut(m,v,v-vec3{0,.935f,0},.043f,.043f);
        strut(m,u,u-vec3{0,.97f,0},.043f,.043f);
      }
    }
  }
  // Saint Sava, Wonderland Road South. A low porch, a crossing under
  // a windowed drum and a narrower gable above each group of three windows.
  void savaChurch(const Church &C, Finish brick, Finish trim, Finish roof, float base, bool fine) {
    const mat4 &X = C.T.X;
    const float b = C.b, a = C.nx1, e = C.eave, B = C.T.b, cross = -2.19f;
    const Finish ledge = S(0x453332, M_METAL, .52f), stone = S(0xb7a18b, M_STONE, .85f),
                 gold = S(0xbc8840, M_METAL, .44f), pale = S(0xe9d7b3, M_PLAIN, .83f);
    auto triplet = [&](MB &m, float c, float bottom) {
      for (int j = -1; j <= 1; ++j)
        trinityLight(m, c + j * 1.01f, bottom, .55f, j ? 2.39f : 3.04f, trim, fine);
    };
    auto blind = [&](MB &m, float c, bool glass) {
      arch(m,c,.13f,1.72f,6.34f,.017f,trim,false,8);
      arch(m,c,.13f,1.56f,6.26f,.03f,brick,false,8);
      if (glass) trinityLight(m,c,2.07f,.64f,2.61f,trim,fine);
      else {
        arch(m,c,.14f,1.12f,4.18f,.049f,trim,false,8);
        arch(m,c,.14f,.85f,4.01f,.068f,brick,false,8);
      }
    };
    // Side aisles stop short of the west gable. Their inner walls face the nave.
    for (float d : {-1.f,1.f}) {
      const float l = d < 0 ? -B : b, r = d < 0 ? -b : B;
      sides(X,{C.nx0,0,l},{a-.58f,C.aisle,r},[&](MB m,float w,int s) {
        if (s > 1 && (s == 2) != (d > 0)) return;
        m.st = brick;
        flatWall(m,0,w,-.37f,C.aisle);
        m.st = ledge;
        m.box({w*.5f,C.aisle,.04f},{w*.5f,.081f,.083f});
        if (s < 2) blind(m,w*.5f,false);
        else {
          for (float x : {1.54f,5.72f,8.49f}) blind(m,d > 0 ? w-x : x,true);
          blind(m,d > 0 ? 1.7f : w-1.7f,false);
        }
      });
      lump(X,{C.nx0,C.aisle-.18f,l},{a-.58f,C.aisle,r},roof);
    }
    sides(X,{C.nx0,0,-b},{a,e,b},[&](MB m,float w,int s) {
      m.st = brick;
      flatWall(m,0,w,-.35f,e);
      if (s < 2) triplet(m,b,s ? 2.11f : 4.63f);
    });
    ridge(X,C.nx0,a,0,b,e,C.rise,roof,brick,.105f);
    // North and south transept ends, with three recessed arches below each triplet.
    const mat4 Q = X * mTrans({cross,0,0}) * mYaw(PI/2);
    const float arm = B + .62f, half = 3.44f;
    sides(Q,{-arm,0,-half},{arm,e,half},[&](MB m,float w,int s) {
      m.st = brick;
      flatWall(m,0,w,-.34f,e);
      if (s > 1) return;
      triplet(m,half,4.06f);
      for (int i = -1; i <= 1; ++i) {
        const float x = half + 1.82f*i;
        arch(m,x,C.floor,1.61f,2.94f,.037f,trim,false,9);
        arch(m,x,C.floor,1.44f,2.85f,.051f,S(0x4b241b,M_BRICK,.87f),false,9);
        arch(m,x,C.floor,1.27f,2.68f,.068f,S(0x713327,M_BRICK,.83f),false,9);
      }
      m.st = stone;
      const vec3 lo{.2f,-.57f,0}, hi{w-.2f,C.floor,1.02f};
      m.bbox(lo,hi);
      if (fine) {
        hold(m,lo,hi,SF_CONCRETE,false);
        hold(m,{0,-.44f,-.62f},{w,e,0},SF_BRICK,false);
        porchSteps(m,base+CURB,fine,half,2.93f,hi.z,C.floor);
      }
    });
    ridge(Q,-arm,arm,0,half,e,C.rise,roof,brick,.11f);
    // Cream octagon. The tops of the eight windows follow the dome.
    MB drum = mb();
    drum.X = X * mTrans({cross,0,0});
    drum.st = pale;
    drum.cyl({0,8.11f,0},{0,11.45f,0},3.12f,3.12f,8,false);
    for (int i=0;i<8;++i) {
      MB q = drum;
      q.X = drum.X * mYaw((i+.5f)*TAU/8) * mTrans({0,0,2.89f});
      arch(q,0,9.06f,2.38f,3.18f,.005f,pale,false,10);
      trinityLight(q,0,9.29f,.82f,2.26f,brick,fine);
    }
    drum.st = S(0x473e46,M_METAL,.59f);
    for (int i=0; i<8; ++i) {
      auto point = [](float t) { return vec3{0,11.34f+2.64f*sinf(t),0}; };
      const float t = i*PI/16, u = (i+1)*PI/16;
      drum.cyl(point(t),point(u),3.19f*cosf(t),i==7 ? .05f : 3.19f*cosf(u),fine ? 32 : 16,false);
    }
    auto finial = [&](MB &m, vec3 p) {
      m.st = gold;
      m.box(p+vec3{0,.61f,0},{.06f,.68f,.059f});
      m.box(p+vec3{0,.91f,0},{.062f,.061f,.42f});
    };
    finial(drum,{0,13.95f,0});
    finial(drum,{a-cross-.07f,e+C.rise,0});
    // Four open round arches, with a return arch at either end.
    MB m = on(X,{a,0,0},{1,0,0});
    const float door = -C.door.front().p.y;
    arch(m,door,C.floor,2.19f,3.14f,.047f,trim,false,10);
    arch(m,door,C.floor,1.94f,3.01f,.063f,S(0x522b1c,M_WOOD,.67f),false,10);
    m.st = stone;
    m.bbox({-4.7f,-.64f,0},{4.7f,C.floor,2.91f});
    if (fine) {
      hold(m,{-4.7f,-.64f,0},{4.7f,C.floor,2.91f},SF_CONCRETE,false);
      porchSteps(m,base+CURB,fine,0,4.29f,2.91f,C.floor);
    }
    m.st = brick;
    m.bbox({-4.61f,4.04f,0},{4.61f,4.41f,2.64f});
    m.st = ledge;
    m.bbox({-4.66f,4.41f,-.02f},{4.66f,4.51f,2.69f});
    auto arcade = [&](MB q,int bays,int shared) {
      for (int i=0; i<=bays; ++i) {
        const float x = 2.2f*i;
        const vec3 lo{x-.21f,C.floor,-.42f}, hi{x+.21f,4.05f,0};
        // The two front corners already have their piers.
        if (i != shared) {
          q.st = brick;
          q.bbox(lo,hi);
          if (fine) hold(q,lo,hi,SF_BRICK,false);
          q.st = stone;
          q.box({x,C.floor+.12f,-.21f},{.225f,.12f,.225f});
        }
        if (i==bays) continue;
        for (int j=0; j<14; ++j) {
          auto arc = [&](int n,float r,float z) {
            const float t = PI*n/14;
            return vec3{x+1.1f+r*cosf(t),2.68f+r*sinf(t),z};
          };
          const vec3 l = arc(j+1,.89f,0), r = arc(j,.89f,0), depth{0,0,-.42f};
          const vec3 u{l.x,4.05f,0}, v{r.x,4.05f,0};
          q.st = brick;
          q.quad(l,r,v,u);
          q.quad(r+depth,l+depth,u+depth,v+depth);
          q.st = trim;
          q.quad(l,l+depth,r+depth,r);
          q.quad(arc(j+1,.89f,.01f),arc(j,.89f,.01f),arc(j,.99f,.01f),arc(j+1,.99f,.01f));
        }
      }
    };
    arcade(on(m.X,{-4.4f,0,2.64f},{0,0,1}),4,-1);
    arcade(on(m.X,{-4.61f,0,.23f},{-1,0,0}),1,1);
    arcade(on(m.X,{4.61f,0,2.43f},{1,0,0}),1,0);
  }
  // Elizabeth Street. Two doors in the portico, with the high nave behind
  // the parapet. The left door is the way into the room.
  void gabrielChurch(const TownHouse &h, const Church &C, Finish brick, Finish trim, Finish roof, bool fine) {
    const Finish stone = S(0x938576,M_STONE,.85f), dark = S(0x393233,M_METAL,.57f),
                 gold = S(0xd6a654,M_METAL,.43f), wood = S(0x974637,M_WOOD,.72f);
    const float e = h.H, deck = C.floor;
    townWalls(h,[&](MB &m,float w,int,vec3,vec3 r) {
      m.st = brick;
      flatWall(m,0,w,-.67f,e);
      m.st = stone;
      flatWall(m,0,w,-.53f,deck,.015f);
      m.st = trim;
      m.box({w*.5f,e-.077f,.05f},{w*.5f,.078f,.13f});
      if (w < 2.7f) return;
      if (w > 12 && facesBearing(r,250)) return;
      if (w > 14 && w < 21) {
        for (int j=-1;j<=1;j++) {
          const float x = w*(.5f+j*.322f);
          trinityLight(m,x,2.67f,j ? 2.38f : 3.77f,5.45f,brick,fine);
          m.st = dark;
          flatWall(m,x-.75f,x+.75f,.43f,1.23f,.034f);
        }
      } else if (w < 3.6f) trinityLight(m,w*.5f,3.08f,1.11f,3.65f,brick,fine);
      else if (w > 5) {
        m.st = dark;
        const int n = (int)(w/3);
        for (int j=0;j<n;j++) {
          const float x = (j+.5f)*w/n;
          for (float y : {2.3f,6.26f}) flatWall(m,x-.77f,x+.77f,y,y+1.68f,.039f);
        }
      }
    });
    townRoof(h,CURB+e,roof);
    MB m = on(C.T.X,{C.nx1,0,0},{1,0,0});
    const float half = C.T.b;
    // Hip over the sanctuary stops at the flat-roofed annex.
    m.st = roof;
    const vec3 a{-8.24f,e+.03f,-3.37f}, b{8.41f,e+.03f,-3.37f},
               c{8.41f,e+.03f,-22.7f}, d{-8.24f,e+.03f,-22.7f},
               u{0,e+2.43f,-11.61f}, v{0,e+2.43f,-14.46f};
    m.quad(a,b,u,u);
    m.quad(b,c,v,u);
    m.quad(c,d,v,v);
    m.quad(d,a,u,v);
    m.st = brick;
    m.box({0,e+.29f,-.17f},{half,.31f,.197f});
    m.st = dark;
    m.box({0,e+.63f,-.154f},{half+.04f,.038f,.22f});
    for (float y : {8.09f,8.37f,9.13f,9.24f}) {
      m.st = trim;
      m.box({0,y,.065f},{half+.043f,.066f,.145f});
    }
    for (float s : {-1.f,1.f}) {
      const float x = 2.12f*s;
      m.st = trim;
      m.box({x,deck+1.62f,.055f},{.96f,1.62f,.088f});
      m.box({x,deck+3.21f,.08f},{1.03f,.121f,.155f});
      m.st = wood;
      flatWall(m,x-.82f,x+.82f,deck,deck+2.35f,.156f);
      m.st = dark;
      flatWall(m,x-.012f,x+.012f,deck,deck+2.35f,.172f);
      flatWall(m,x-.79f,x+.79f,deck+2.44f,deck+2.99f,.168f);
      m.st = trim;
      for (int j=-1;j<=1;j++)
        m.box({x+.39f*j,deck+2.72f,.176f},{.022f,.283f,.016f});
      m.st = gold;
      for (float dx : {-.1f,.1f}) m.box({x+dx,deck+1.09f,.19f},{.018f,.19f,.019f});
    }
    for (float x : {-2.12f,0.f,2.12f}) {
      m.st = trim;
      m.box({x,6.52f,.051f},{.609f,.931f,.061f});
      m.st = dark;
      flatWall(m,x-.522f,x+.522f,5.68f,7.36f,.124f);
      m.st = trim;
      m.box({x,6.52f,.138f},{.529f,.026f,.026f});
      m.box({x,6.52f,.139f},{.019f,.841f,.02f});
      m.box({x,5.56f,.1f},{.665f,.069f,.121f});
    }
    m.st = stone;
    const vec3 l{-3.99f,-.86f,.018f}, r{3.99f,deck,1.48f};
    m.bbox(l,r);
    if (fine) hold(m,l,r,SF_CONCRETE,false);
    const vec2 foot = porchSteps(m,h.base,fine,0,3.13f,r.z,deck);
    for (float x : {-3.05f,0.f,3.05f}) {
      const vec3 top{x,deck+.92f,r.z}, low{x,foot.y+.92f,foot.x};
      m.st = dark;
      for (vec3 p : {top,low}) m.cyl(p-vec3{0,.92f,0},p,.026f,.026f,6);
      if (foot.x > r.z) m.cyl(top,low,.034f,.034f,8);
    }
    for (int j=-3;j<=3;j+=2) porticoShaft(m,j*1.06f,deck,7.7f,.886f,.362f,trim,false,fine);
    m.st = trim;
    m.bbox({-3.96f,7.7f,.046f},{3.96f,9.21f,1.36f});
    if (fine) hold(m,{-3.96f,7.7f,.046f},{3.96f,9.21f,1.36f},SF_CONCRETE,false);
    for (float y : {7.77f,7.93f,8.92f,9.17f})
      m.box({0,y,1.36f},{4.08f,.061f,.164f});
    if (fine) for (int j=-46;j<=46;j++) m.box({j*.147f,9.01f,.206f},{.036f,.074f,.064f});
    shopName(m,"Ethiopian Orthodox Tewahedo",8,0,8.61f,1.389f,7.36f,.288f,0x353034,0,false);
    shopName(m,"Qulibie Saint Gabriel Church",8,0,8.26f,1.389f,7.36f,.277f,0x353034,0,false);
    shopName(m,"430",0,0,4.37f,.071f,.58f,.218f,0xe8dfcb,0,false);
    // Small gilded cupola on a square base. The cross has flared ends.
    m.st = trim;
    m.box({0,9.89f,-1.62f},{1.026f,.498f,1.026f});
    m.st = gold;
    m.cyl({0,10.38f,-1.62f},{0,10.94f,-1.62f},1.187f,1.127f,12);
    for (int j=0;j<7;j++) {
      float t = PI*j/14, q = PI*(j+1)/14;
      m.cyl({0,10.94f+1.09f*sinf(t),-1.62f},{0,10.94f+1.09f*sinf(q),-1.62f},
            1.127f*cosf(t),std::max(.015f,1.127f*cosf(q)),12,false);
    }
    m.cyl({0,12,-1.62f},{0,12.88f,-1.62f},.039f,.039f,8);
    const vec3 centre{0,12.9f,-1.62f};
    for (vec3 f : {vec3{1,0,0},vec3{0,1,0}}) for (float s : {-1.f,1.f})
      m.cyl(centre,centre+f*(s*.334f),.045f,.127f,4);
    if (fine) hold(m,{-1.03f,e,-2.65f},{1.03f,11.72f,-.59f},SF_METAL,false);
  }
  // Grace Assembly at King and Adelaide. Round tracery above straight lights,
  // twelve small circles in the nave and eight petals on the corner tower.
  static void graceLight(MB m, float x, float y, float r, float below, Finish trim, bool fine, int n) {
    const float sill = y-r-below;
    arch(m,x,sill-.12f,r*2+.41f,r*2+below+.33f,.047f,trim,false,12);
    arch(m,x,sill,r*2,r*2+below,.075f,leaded(),false,12);
    m.st = trim;
    m.box({x,sill-.066f,.078f},{r+.23f,.071f,.105f});
    if (!fine) return;
    m.st = S(0xb3ab95,M_STONE,.85f);
    const int panes = n==12 ? 6 : 2;
    for (int j=1;j<panes;j++) m.box({x+r*(2.f*j/panes-1),sill+below*.5f,.103f},{.024f,below*.5f,.02f});
    for (int j=1;j<=3;j++) m.box({x,sill+below*j/3,.102f},{r,.018f,.017f});
    auto circle = [&](float a,float b,float radius,int count) {
      for (int i=0;i<count;i++) {
        const float u = TAU*i/count, v = TAU*(i+1)/count;
        strip(m,{a+radius*cosf(u),b+radius*sinf(u),.116f},
                {a+radius*cosf(v),b+radius*sinf(v),.116f},{0,0,1},.028f*r);
      }
    };
    circle(x,y,.99f*r,36);
    circle(x,y,.174f*r,16);
    for (int j=0;j<n;j++) {
      const float a = TAU*j/n, u = cosf(a)*r, v = sinf(a)*r;
      strip(m,{x+.17f*u,y+.17f*v,.113f},{x+.606f*u,y+.606f*v,.113f},{0,0,1},.032f*r);
      circle(x+.793f*u,y+.793f*v,.193f*r,12);
    }
  }
  void graceFront(MB m, const Church &C, float base, Finish brick, Finish trim, bool fine) {
    const float c = C.b, top = C.eave+C.rise;
    graceLight(m,c,11.96f,1.91f,2.37f,trim,fine,12);
    graceLight(m,c+7.12f,7.37f,.586f,2.34f,trim,fine,8);
    for (float s : {-1.f,1.f}) {
      for (int i=-1;i<=1;i++) trinityLight(m,c+s*3.31f+i*.657f,4.54f,.391f,1.52f,trim,fine);
      m.st = trim;
      strip(m,{c,top,.095f},{c+s*c,C.eave,.095f},{0,0,1},.36f);
      if (fine) for (int j=0;j<32;j++) {
        const float t = (j+.5f)/32;
        m.box({c+s*c*t,top-C.rise*t-.34f,.05f},{c/64,.176f,.057f});
      }
    }
    for (float x : {c+5.57f,2*c-.18f}) {
      m.st = trim;
      m.box({x,4.12f,.11f},{.203f,4.18f,.23f});
      for (float y : {4.29f,8.31f}) m.box({x,y,.14f},{.241f,.101f,.271f});
    }
    // Two arched entrances under a small gable. The left opens to the nave.
    const Finish dark = S(0x372921,M_WOOD,.75f);
    const float deck = C.floor;
    m.st = brick;
    m.quad({c-2.57f,3.55f,.049f},{c+2.57f,3.55f,.049f},{c,6.12f,.049f},{c,6.12f,.049f});
    for (float s : {-1.f,1.f}) {
      const float x = c+1.16f*s;
      m.st = trim;
      strut(m,{c,6.12f,.16f},{c+2.62f*s,3.39f,.16f},.157f,.182f);
      arch(m,x,deck,2.33f,3.59f,.09f,trim,false,9);
      arch(m,x,deck,1.957f,3.37f,.141f,dark,false,9);
      arch(m,x,deck+2.37f,1.72f,.883f,.154f,leaded(),false,9);
      m.st = dark;
      for (float q : {-1.f,1.f}) strip(m,{x,deck+2.37f,.167f},{x+q*.61f,deck+3,.167f},{0,0,1},.049f);
      m.box({x,deck+1.18f,.16f},{.026f,1.18f,.035f});
    }
    m.st = trim;
    m.box({c,6.31f,.171f},{.051f,.42f,.06f});
    m.box({c,6.46f,.171f},{.221f,.051f,.06f});
    m.st = dark;
    m.box({c,4.24f,.109f},{.341f,.202f,.07f});
    shopName(m,"360",0,c,4.24f,.192f,.534f,.23f,0xeae5d7,0,false);
    m.st = trim;
    const vec3 a{c-2.43f,-.58f,.01f}, b{c+2.43f,deck,.76f};
    m.bbox(a,b);
    if (fine) hold(m,a,b,SF_CONCRETE,false);
    porchSteps(m,base+CURB,fine,c,2.43f,b.z,deck);
  }
  static void graceTower(MB m, float w, float h, int side, Finish trim, bool fine) {
    const float c = w*.5f;
    m.st = trim;
    for (float y : {h-.12f,h-1.86f,h-6.94f}) m.box({c,y,.036f},{c,.078f,.09f});
    disc(m,c,h-4.68f,1.13f,.049f,trim);
    disc(m,c,h-4.68f,.914f,.075f,leaded());
    if (fine) {
      disc(m,c,h-4.68f,.17f,.12f,trim);
      for (int i=0;i<8;i++) {
        const float a = TAU*i/8;
        strip(m,{c,h-4.68f,.1f},{c+.91f*cosf(a),h-4.68f+.91f*sinf(a),.1f},{0,0,1},.053f);
      }
    }
    if (side==1 || side==3) return;
    graceLight(m,c,7.67f,.594f,2.51f,trim,fine,8);
    m.st = S(0xf2ead9,M_PLAIN,.77f);
    m.box({c,h-1,.108f},{1.45f,.724f,.073f});
    m.st = S(0x709ab2,M_PLAIN,.65f);
    flatWall(m,c-1.42f,c+1.42f,h-1.69f,h-1.13f,.194f);
    disc(m,c,h-.833f,.473f,.205f,S(0x964438));
    disc(m,c,h-.833f,.421f,.213f,S(0x48816e));
    disc(m,c,h-.833f,.338f,.221f,S(0x1e3058));
    shopName(m,"RCCG - GRACE ASSEMBLY",0,c,h-1.51f,.228f,2.48f,.174f,0x202025,0,false);
    if (!side) {
      m.st = S(0xe6e4dd);
      m.box({c,4.14f,.11f},{1.41f,.413f,.087f});
      shopName(m,"RCCG GRACE ASSEMBLY",0,c,4.23f,.211f,2.51f,.18f,0x20243b,0,false);
      shopName(m,"LONDON",0,c,3.99f,.211f,1.24f,.137f,0x20243b,0,false);
    }
  }
  // Calvary United on Ridout. Four lights under a round arch between
  // the towers, two in the taller tower, one in each lower opening.
  static void calvaryLights(MB m, float x, float y, float w, float h, int n, Finish brick, bool fine) {
    const Finish frame = S(0xe1d8c7, M_STONE, .8f), glass = S(0x344957, M_METAL, .28f, .077f);
    const float r = w*.5f, spring = y+h-r, bay = w/n;
    arch(m, x, y-.08f, w+.34f, h+.26f, .055f, brick, false, 10);
    arch(m, x, y, w, h, .082f, glass, false, 10);
    m.st = S(0xaf9b82, M_STONE, .81f);
    m.box({x,y-.063f,.105f},{r+.12f,.068f,.105f});
    if (!fine) return;
    for (int j=0;j<n;j++) {
      const float p = x-r+bay*(j+.5f);
      m.st = S(0x748285, M_METAL, .5f);
      for (float s : {-.167f,.167f}) flatWall(m,p+s*bay-.012f,p+s*bay+.012f,y,spring,.095f);
      for (float t=y+.44f;t<spring;t+=.44f) flatWall(m,p-bay*.49f,p+bay*.49f,t,t+.023f,.096f);
      m.st = frame;
      bow(m,p,spring,bay-.066f,bay*.46f,.062f,.113f,12);
    }
    m.st = frame;
    for (int j=0;j<=n;j++) {
      const float t = j*bay-r;
      const float up = n==4 && j==2 ? .07f : sqrtf(std::max(0.f,r*r-t*t));
      flatWall(m,x+t-.034f,x+t+.034f,y,spring+up,.11f);
    }
    if (n==4) {
      for (float s : {-1.f,1.f})
        strip(m,{x,spring,.112f},{x+s*bay,spring+r*.86f,.112f},{0,0,1},.08f);
      disc(m,x,spring+r*.7f,.51f,.129f,frame);
      disc(m,x,spring+r*.7f,.417f,.139f,glass);
    }
  }
  void calvaryFront(const TownHouse &h, const Church &c, Finish brick, Finish trim, Finish roof, bool fine) {
    const Finish pale = S(0xebe1cf,M_WOOD,.76f), wood = S(0x684029,M_WOOD,.8f),
                 iron = S(0x292727,M_METAL,.64f), glass = S(0x3b444e,M_METAL,.26f,.037f);
    MB m = on(c.T.X,{c.nx1,0,0},{1,0,0});
    calvaryLights(m,0,5.97f,3.87f,4.02f,4,brick,fine);
    for (int i=-1;i<=1;i++) {
      arch(m,i*.61f,10.94f,.414f,1.48f,.061f,S(0x603526,M_BRICK,.83f),false);
      arch(m,i*.61f-.038f,10.94f,.316f,1.42f,.074f,brick,false);
    }
    m.st = trim;
    m.box({0,10.89f,.093f},{.91f,.061f,.107f});
    for (int i=0;i<4;i++) calvaryLights(m,(i-1.5f)*1.19f,1.91f,.782f,2.38f,1,brick,fine);
    const float rise = c.eave+c.rise;
    for (float s : {-1.f,1.f}) {
      m.st = trim;
      strut(m,{0,rise,.057f},{s*c.b,c.eave,.057f},.144f,.166f);
      const float x = s*6.14f, th = s<0 ? c.th : 12.75f, r = 2.49f, deck = c.floor;
      // Both doorways are in the forward wall of a tower.
      const float front = c.nx1+1.04f;
      sides(c.T.X,{front-4.98f,0,-x-r},{front,th,-x+r},[&](MB q,float w,int side) {
        q.st = brick;
        flatWall(q,0,w,-.36f,th);
        for (float a : {.31f,w-.31f}) q.box({a,(th-1.09f)*.5f,.04f},{.31f,(th-1.09f)*.5f,.116f});
        for (int j=0;j<4;j++) q.box({r,th-1.93f-j*.079f,.059f},{r-.55f,.026f,.067f});
        q.st = trim;
        q.box({r,th-1.06f,.067f},{r+.19f,.12f,.286f});
        q.st = roof;
        q.box({r,th-.91f,.087f},{r+.23f,.071f,.311f});
        q.box({r,th,.04f},{r+.08f,.052f,.144f});
        if (side==1) return;
        if (s<0) calvaryLights(q,r,10.57f,1.89f,3.15f,2,brick,fine);
        if (side) return;
        for (float a : {r-.67f,r+.67f}) {
          q.st = glass;
          flatWall(q,a-.39f,a+.39f,6.55f,8.82f,.037f);
          q.st = trim;
          q.box({a,8.91f,.081f},{.51f,.118f,.125f});
          q.box({a,6.51f,.081f},{.46f,.052f,.12f});
        }
      });
      m.st = roof;
      m.box({x,th-.06f,-1.45f},{r,.052f,r});
      if (fine) {
        // Collision either side of the passage stops at the nave wall.
        for (float t : {-1.f,1.f}) {
          const float z = -x+t*1.71f;
          lumpSolid(c.T.X,{c.nx1,0,z-.78f},{front,th,z+.78f});
        }
        lumpSolid(c.T.X,{front-4.98f,c.eave,-x-r},{front,th,-x+r});
      }
      arch(m,x,deck,2.07f,3.48f,1.121f,trim,false);
      arch(m,x,deck,1.86f,3.29f,1.148f,wood,false);
      arch(m,x,deck+2.39f,1.72f,.871f,1.163f,glass,false);
      m.st = trim;
      const vec3 a{x-1.57f,-.62f,1.04f}, b{x+1.57f,deck,3.09f};
      m.bbox(a,b);
      if (fine) hold(m,a,b,SF_CONCRETE,false);
      const vec2 foot = porchSteps(m,h.base+CURB,fine,x,1.56f,b.z,deck);
      for (float t : {-1.f,1.f}) {
        const float p = x+t*1.33f;
        for (float z : {1.42f,2.86f}) {
          m.st = brick;
          m.box({p,deck+.42f,z},{.219f,.42f,.22f});
          m.st = pale;
          m.box({p,deck+1.64f,z},{.128f,.82f,.123f});
          for (float y : {deck+.84f,deck+2.37f}) m.box({p,y,z},{.22f,.091f,.214f});
          if (fine) hold(m,{p-.14f,deck,z-.13f},{p+.14f,deck+2.43f,z+.13f},SF_CONCRETE,false);
        }
        m.st = pale;
        m.box({p,deck+2.54f,2.06f},{.21f,.102f,1.16f});
        strut(m,{x,deck+4.19f,3.21f},{x+1.57f*t,deck+2.56f,3.21f},.145f,.15f);
        m.st = iron;
        strut(m,{p,deck+.84f,3.f},{p,foot.y+.84f,foot.x},.053f,.053f);
        for (float u : {.1f,.5f,.95f}) {
          const float y = lerp(deck,foot.y,u);
          m.box({p,y+.35f,lerp(3.f,foot.x,u)},{.021f,.48f,.021f});
        }
      }
      m.st = pale;
      // The arch opens through the gable to the underside of the porch roof.
      const float footY = deck+2.56f, peakY = deck+4.19f;
      for (float t : {-1.f,1.f}) {
        const float edge = x+t*1.69f;
        m.st = roof;
        const vec3 a{x,peakY+.057f,1.03f}, b{x,peakY+.057f,3.32f},
                   d{edge,footY-.072f,1.03f}, e{edge,footY-.072f,3.32f};
        m.quad(a,b,e,d);
        m.quad(d,e,b,a);
      }
      m.st = pale;
      const auto arc = [&](int i) {
        if (i == 0 || i == 18) return vec3{x+(i ? 1.57f : -1.57f),footY,3.19f};
        const float u = (i-1)*PI/16;
        return vec3{x-1.12f*cosf(u),footY+.95f*sinf(u),3.19f};
      };
      const auto top = [&](vec3 v) {
        return vec3{v.x,peakY-fabsf(v.x-x)*1.63f/1.57f,3.19f};
      };
      for (int j=0;j<18;j++) {
        const vec3 l = arc(j), r = arc(j+1);
        m.quad(l,r,top(r),top(l));
      }
      bow(m,x,footY,2.24f,.95f,.083f,3.225f,16);
    }
  }
  void townChurch(const TownHouse &h, const TownLook &k, bool fine) {
    const Church C = churchPlan(h);
    const Mark from = mark();
    const TownFront &T = C.T;
    const bool whole = C.whole, open = C.open && fine;
    const unsigned trimc = C.trim;
    const bool pioneer = k.has("pioneer");
    const Finish W_ = pioneer ? S(C.wall,M_PLAIN,.82f) : townMat(k, C.wall, "brick"), trim = S(trimc, M_STONE, .85f, 0, 1), roof = pioneer ? S(0x87949c,M_METAL,.51f) : S(C.roof, M_ROOF, .9f);
    const float b = C.b, eave = C.eave, rise = C.rise, aisle = C.aisle, a = T.a;
    const unsigned bars = k.ink("tracery", 0);
    const bool askin = k.has("askin"), wesley = k.has("wesley"), mary = k.has("mary");
    const bool trinity = k.has("trinity");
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
    if (k.has("sava") || k.has("gabriel")) {
      if (k.has("gabriel")) gabrielChurch(h,C,W_,trim,roof,fine);
      else savaChurch(C,W_,trim,roof,h.base,fine);
      if (open) churchOpen(h,C,from);
      else if (fine) townSolid(h,0,CURB+eave);
      return;
    }
    const bool grace = k.has("grace");
    const bool nelson = k.has("nelson");
    const bool fsa = k.has("fsa");
    const bool calvary = k.has("calvary");
    if (calvary) {
      townWalls(h, [&](MB &m, float w, int, vec3, vec3 normal) {
        const vec2 mid = C.local(xform(m.X, {w*.5f,0,0}));
        if (mid.y > -b+.15f && mid.x > C.nx0) return;
        m.st = W_;
        flatWall(m,0,w,-.44f,aisle);
        m.st = roof;
        m.box({w*.5f,aisle,.014f},{w*.5f,.087f,.126f});
        if (w < 5) return;
        const bool doors = facesBearing(normal,263) && w > 14;
        const int count = int(w/2.65f);
        for (int j=0;j<count;j++) {
          const float x = w*(j+.5f)/count;
          m.st = trim;
          flatWall(m,x-.95f,x+.95f,doors && j==count-1 ? 0 : 1.61f,3.53f,.044f);
          m.st = S(0x35414b,M_METAL,.29f);
          flatWall(m,x-.88f,x+.88f,1.69f,3.44f,.071f);
          if (doors && j==count-1) {
            m.st = S(0x805638,M_WOOD,.67f);
            for (float side : {-1.f,1.f}) m.box({x+side*.438f,1.17f,.082f},{.42f,1.17f,.064f});
          }
        }
      });
      townRoof(h,CURB+aisle,roof);
    } else if (nelson) {
      // The low hall behind the east wall.
      townWalls(h, [&](MB &m, float w, int e, vec3, vec3) {
        if (e > 2) return;
        m.st = W_;
        flatWall(m, 0, w, -.25f, aisle);
        m.st = S(0x946f57, M_STONE, .89f);
        flatWall(m, 0, w, -.25f, C.floor, .022f);
        if (e == 1)
          for (float x : {2.f, 5.f, 8.f}) trinityLight(m, x, 2.31f, 1.26f, 2.42f, trim, fine);
      });
      townRoof(h, CURB + aisle, roof);
    } else if (trinity) {
      // Two projecting arms with a triplet in each gable.
      townWalls(h, [&](MB &m, float w, int e, vec3, vec3) {
        if (e != 1 && e != 2 && e != 3 && e != 7 && e != 8 && e != 9) return;
        m.st = W_;
        flatWall(m, 0, w, -.18f, eave - .12f);
        const Finish border = S(0x683a33, M_BRICK, .86f, 0, .67f);
        if (w > 8) {
          const float c = w * .5f;
          m.quad({0,eave-.14f,0}, {w,eave-.14f,0}, {c,eave+1.74f,0}, {c,eave+1.74f,0});
          m.st = roof;
          for (float d : {-1.f, 1.f}) {
            const vec3 u{c, eave+1.76f, .115f}, v{c + d * (c+.08f), eave-.125f, .115f}, back{0,0,-4.4f};
            if (d > 0) m.quad(u,v,v+back,u+back);
            else m.quad(v,u,u+back,v+back);
          }
          for (int i = -1; i <= 1; i++)
            trinityLight(m, c + i * 1.93f, 1.26f, i ? .93f : 1.59f, i ? 4.36f : 4.82f, border, fine);
          disc(m, c, eave + .23f, .42f, .07f, border);
          disc(m, c, eave + .23f, .33f, .086f, S(0x442926, M_METAL, .78f));
        } else trinityLight(m, w * .5f, 1.26f, .87f, 4.41f, border, fine);
      });
      townRoof(h, CURB + eave - .14f, roof);
    } else if (fsa) {
      // The low hall wraps around the east side. Keep the slope of
      // the glass link visible just below the eaves of the church.
      townWalls(h,[&](MB &m, float w, int, vec3, vec3) {
        const vec2 mid = C.local(xform(m.X,{w*.5f,0,0}));
        if (mid.y > b-.2f && mid.x < a-4.3f && mid.x > -a+.5f) return;
        m.st = W_;
        flatWall(m,0,w,-.26f,aisle);
        m.st = trim;
        m.box({w*.5f,aisle,.04f},{w*.5f,.105f,.18f});
        const int n = int(w/3.32f);
        for (int i=0; i<n; ++i) {
          const float x = w*(i+.5f)/n;
          if (mid.x > a-2 && fabsf(C.local(xform(m.X,{x,0,0})).y) < 4.78f) continue;
          lancet(m,x,1.03f,1.23f,3.18f,trim,fine,bars);
        }
      });
      townRoof(h,CURB+aisle,roof);
      MB link = mb();
      link.X = T.X;
      const float l = -a+11.2f, r = -a+20.6f;
      link.st = S(0x415d5c,M_METAL,.32f);
      link.quad({r,10,-b},{r,aisle,-b-4},{l,aisle,-b-4},{l,10,-b});
      link.quad({l,10,-b},{l,aisle,-b-4},{l,aisle,-b},{l,aisle,-b});
      link.quad({r,10,-b},{r,aisle,-b},{r,aisle,-b-4},{r,aisle,-b-4});
      link.st = trim;
      for (int i=0; i<=10; ++i) {
        const float x = lerp(l,r,i*.1f);
        link.cyl({x,10,-b},{x,aisle,-b-4},.066f,.066f,5);
      }
    } else if (!whole || aisle < eave - .5f) {
      townWalls(h, [&](MB &m, float w, int, vec3, vec3) {
        m.st = W_;
        flatWall(m, 0, w, 0, aisle);
        if ((wesley || mary || k.has("talbot")) && C.local(xform(m.X, {w * .5f, 0, 0})).x > a - 1) return;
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
      if (k.has("triplet") && T.b > b + 1.5f) {
        // The lower roofs rise to the sides of the nave. On Hill Street
        // the outline cuts in at the corner, so close the end under the roof.
        const float width = T.b - b, high = eave - .68f, end = a - .12f;
        for (int side : {-1, 1}) {
          const float l = side < 0 ? -T.b : b, r = l + width;
          lump(T.X, {-a, -.2f, l}, {end, aisle, r}, W_);
          if (fine) lumpSolid(T.X, {-a, 0, l}, {end, aisle, r});
          MB q = mb();
          q.X = T.X;
          q.st = roof;
          const float y0 = side < 0 ? aisle : high, y1 = side < 0 ? high : aisle;
          q.quad({-a, y0, l}, {-a, y1, r}, {end, y1, r}, {end, y0, l});
          q.st = W_;
          q.quad({end, aisle, r}, {end, aisle, l}, {end, y0, l}, {end, y1, r});
          q.quad({-a, aisle, l}, {-a, aisle, r}, {-a, y1, r}, {-a, y0, l});
          q = on(T.X, {end, 0, r}, {1, 0, 0});
          q.st = trim;
          strip(q, {0, y1, .12f}, {width, y0, .12f}, {0, 0, 1}, .18f);
          lancet(q, width * .5f, 2.24f, .84f, 2.98f, trim, fine, bars);
        }
      } else if (!k.has("talbot")) {
        float back = -a + 1 + C.apse;
        if (C.apse > 0) {  // behind the crossing the walls are no wider than the nave: nothing for it to lie on
          float wide = a;
          for (vec2 q : h.p)
            if (const vec2 l = C.local({q.x, 0, q.y}); fabsf(l.y) > b + .5f) wide = std::min(wide, l.x);
          back = std::max(back, wide + .3f);
        }
        ridge(T.X, back, a - .4f, 0, std::min(T.b, b * 1.75f) - .3f, aisle, (eave - aisle) * 1.35f, roof, W_, .2f);  // what leans on the nave; its upper half is inside
      }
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
      if (pioneer) {
        if (s < 2) villageBoards(m,w,eave,rise,fine);
        else villageSide(m,C,w,s==3,h.base,fine);
        return;
      }
      if (s < 2) return;
      if (grace) {
        const float bay = (w-3.94f)/6;
        m.st = trim;
        m.box({w*.5f,eave-.29f,.051f},{w*.5f,.16f,.119f});
        for (int i=0;i<6;i++) {
          const float x = (s==2 ? 0.f : 3.94f)+(i+.5f)*bay;
          trinityLight(m,x,3.22f,1.03f,5.12f,trim,fine);
          m.st = W_;
          m.box({x-bay*.5f,4.74f,.042f},{.153f,4.8f,.142f});
          m.st = trim;
          arch(m,x,.33f,1.08f,1.84f,.043f,trim,false);
          arch(m,x,.32f,.87f,1.65f,.068f,W_,false);
        }
        return;
      }
      if (nelson) {
        const float c = w * .5f;
        m.st = S(0x946f57, M_STONE, .89f);
        flatWall(m, 0, w, -.22f, C.floor, .019f);
        for (float d : {-1.f, 1.f})
          trinityLight(m, c + d * 6.37f, 3.12f, 1.07f, 3.81f, trim, fine);
        for (int j=-1; j<=1; ++j) {
          const float x = c + j * 1.94f;
          trinityLight(m, x, 3.12f, 1.03f, 3.81f, trim, fine);
          m.st = trim;
          flatWall(m, x-.62f, x+.62f, .51f, 1.37f, .06f);
          m.st = S(0x393039, M_METAL, .33f);
          flatWall(m, x-.54f, x+.54f, .57f, 1.31f, .071f);
        }
        ridge(m.X * mYaw(PI / 2), -4.65f, .06f, -c, 3.61f, eave, 2.01f, roof, W_, .19f);
        disc(m, c, eave + .69f, .39f, .105f, trim);
        disc(m, c, eave + .69f, .32f, .117f, S(0x392627));
        m.st = S(0x4d4643, M_METAL, .5f);
        m.box({c,eave+2.5f,0}, {.039f,.51f,.044f});
        m.box({c,eave+2.7f,0}, {.24f,.039f,.044f});
        return;
      }
      if (trinity) {
        for (float x : {3.26f, w - 3.26f})
          trinityLight(m, x, 1.48f, .88f, 4.06f, S(0x683a33, M_BRICK, .86f), fine);
        return;
      }
      if (fsa) {
        const int n = Church::bays(w);
        for (int i=0; i<n; ++i) {
          const float x = w*(i+.5f)/n;
          lancet(m,x,2.14f,2.26f,8.13f,trim,fine,bars);
          if (!i) continue;
          m.st = W_;
          m.box({i*w/n,4.92f,.21f},{.32f,5.05f,.28f});
          m.st = trim;
          m.box({i*w/n,9.99f,.22f},{.37f,.098f,.32f});
        }
        m.st = trim;
        m.box({w*.5f,eave-.16f,.055f},{w*.5f,.12f,.19f});
        return;
      }
      const int n = Church::bays(w);
      if (k.has("greyentry")) return greyStreet(m, h.base, w, n, s == 3, trim, fine);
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
    const bool basilica = tw == "twin" && k.has("rose") && crown == "pin";
    const Finish cc = S(k.ink("crowncol", 0x3f5a4c), M_METAL, .6f, 0, .25f);
    {
      MB m = on(T.X, {nx1, 0, b}, {1, 0, 0});
      const float c = b;
      if (pioneer) {
        villageBelfry(C,roof);
        villageWindow(m,c,1.26f,4.6f,fine,true);
        for (float d : {-1.f,1.f}) {
          villageWindow(m,c+1.29f*d,.55f,3.43f,fine);
          villageWindow(m,c+3.12f*d,.51f,2.43f,fine);
        }
        m.st=S(0xeee9df,M_PLAIN,.76f);
        m.box({c,1.42f,.108f},{1.83f,.071f,.128f});
      } else if (calvary) {
        calvaryFront(h,C,W_,trim,roof,fine);
      } else if (grace) {
        graceFront(m,C,h.base,W_,trim,fine);
      } else if (nelson) {
        nelsonFront(m, C, h.base, W_, trim, fine);
      } else if (mary) {
        maryFront(m, c, eave + rise, eave, h.base, C.door[0].w, W_, trim, cc, fine);
      } else if (wesley) {
        wesleyWall(m, c, 0, h.base, C.door[0].p.y, C.door[0].w, fine);
      } else if (askin) {
        askinGable(m, c, eave + rise, eave, W_, trim, fine);
        askinEntry(m, c - C.door[0].p.y, C.door[0].w, h.base, trim, fine);
      } else if (trinity) {
        trinityEntry(m, b, eave, rise, W_, trim, C.door[0].w, fine);
        if (fine) {
          m.st = S(0x938e84, M_STONE, .89f);
          auto path = [&](float dx, float z) {
            const vec3 p = xform(m.X, {b + dx, 0, z});
            return vec3{b + dx, gTown.lift(p) - h.base + .031f, z};
          };
          for (int i = 0; i < 5; ++i) {
            const float z = 1.48f + i * .84f;
            m.quad(path(-2.16f, z), path(-2.16f, z + .84f), path(2.16f, z + .84f), path(2.16f, z));
          }
        }
      } else if (k.has("talbot")) {
        talbotFront(m, b, std::min(T.b - .21f, b + 5.4f), eave, eave + rise, W_, trim, roof, fine);
        if (fine) {
          m.st = S(0xaaa398, M_STONE, .86f);
          const auto walk = [&](int j, float offset) {
            const float z = 1.36f + .75f * j;
            const vec3 p = xform(m.X, {b + offset, 0, z});
            return vec3{b + offset, gTown.lift(p) - h.base + .03f, z};
          };
          for (int j = 0; j < 5; ++j)
            m.quad(walk(j, -1.55f), walk(j + 1, -1.55f), walk(j + 1, 1.55f), walk(j, 1.55f));
        }
      } else if (k.has("greyentry")) {
        wellingtonGable(m, b, eave, rise, trim, fine);
      } else if (k.has("triplet")) {  // Christ Church on Wellington
        const float top = eave + rise;
        const Finish edge = S(0x937e60, M_STONE, .9f, 0, .5f);
        if (fine) {
          // The short walk from the Wellington sidewalk to the steps.
          m.st = S(0xada594, M_STONE, .87f, 0, .5f);
          const auto walk = [&](int n, float dx) {
            const float z = 1.25f + n * .88f;
            const vec3 p = xform(m.X, {c + dx, 0, z});
            return vec3{c + dx, gTown.lift(p) - h.base + .034f, z};
          };
          for (int j = 0; j < 12; ++j)
            m.quad(walk(j, -1.35f), walk(j + 1, -1.35f), walk(j + 1, 1.35f), walk(j, 1.35f));
        }
        for (float x : {.25f, 2 * b - .25f}) {
          m.st = W_;
          m.bbox({x - .26f, 0, -.2f}, {x + .26f, eave + .08f, .19f}, 16);
          m.st = trim;
          for (float y : {1.f, eave})
            m.box({x, y, .02f}, {.31f, .105f, .24f});
        }
        for (int i = -1; i <= 1; ++i)
          lancet(m, c + i * 1.35f, 6.17f, .77f, i ? 2.82f : 3.38f, edge, fine, bars);
        m.st = trim;
        m.box({c, 5.89f, .125f}, {2.31f, .08f, .19f});
        arch(m, c, 10.0f, 1.12f, 1.89f, .08f, edge);
        arch(m, c, 10.18f, .65f, 1.44f, .13f, S(0x302a24, M_PLAIN, .91f));
        if (fine) {
          m.st = trim;
          for (int j = 0; j < 9; j++) {
            const float r = .31f - .05f * std::max(0, j - 5);
            flatWall(m, c - r, c + r, 10.24f + j * .145f, 10.29f + j * .145f, .16f);
          }
        }
        m.st = edge;
        for (float d : {-1.f, 1.f}) strip(m, {c, top - .41f, .09f}, {c + d * (b - .34f), eave, .09f}, {0, 0, 1}, .23f);
        m.st = S(0x395945, M_METAL, .74f);
        m.box({c, top + .53f, 0}, {.055f, .72f, .055f});
        m.box({c, top + .88f, 0}, {.38f, .05f, .056f});
      } else if (basilica) {
        // St Peter's, Dufferin Avenue. The rose fits above the porch
        // between the inner buttresses, under three niches and the cross.
        const float R = 3.01f, y = 13.33f;
        arch(m, c, 9.44f, 7.85f, 9.26f, .035f, trim);
        arch(m, c, 9.48f, 7.39f, 8.84f, .053f, W_);
        rose(m, c, y, R, trim, fine);
        if (fine) {
          disc(m, c, y, .43f, .215f, trim, 12);
          for (int j = 0; j < 12; j++) {
            const float a = j * TAU / 12, x = c + cosf(a) * R * .79f, v = y + sinf(a) * R * .79f;
            for (int i = 0; i < 4; i++) {
              const float t = a + i * PI / 2;
              disc(m, x + .19f * cosf(t), v + .19f * sinf(t), .26f, .228f, trim, 10);
              disc(m, x + .19f * cosf(t), v + .19f * sinf(t), .187f, .244f, leaded(), 10);
            }
          }
          for (int i = -1; i <= 1; i++) {
            const float x = c + 1.17f * i, h = i ? 2.24f : 3.53f;
            arch(m, x, 18.91f, 1.28f, h, .09f, trim);
            arch(m, x, 19.07f, .78f, h - .54f, .14f, W_);
          }
          for (float dx : {-3.f, 3.f}) {
            disc(m, c + dx, 10.27f, .47f, .18f, trim);
            disc(m, c + dx, 10.27f, .25f, .21f, W_);
          }
        }
        m.st = trim;
        for (float y0 : {9.25f, 18.7f}) m.box({c, y0, .23f}, {4.67f, .14f, .31f});
        m.st = S(0x8a7750, M_METAL, .54f);
        const float top = eave + rise;
        m.box({c, top + .48f, 0}, {.073f, .92f, .074f});
        m.box({c, top + .91f, 0}, {.46f, .071f, .078f});
      } else if (k.has("rose")) {
        rose(m, c, eave * .86f, b * .52f, trim, fine);
        arch(m, c, eave + rise * .42f, 1.9f, rise * .3f, .07f, trim);
      } else if (tw != "front" && tw != "part")
        lancet(m, c, eave * .55f, b * .62f, eave * .45f + rise * .5f, trim, fine, bars ? bars : 0xd8d4c8);
      if (tw == "none" || tw == "part" || tw == "right" || tw == "left" || tw == "twin" || tw == "steeple") {
        if (!askin && !wesley && !mary && !grace && !calvary && !nelson && !pioneer && !trinity && !k.has("talbot") && !k.has("greyentry")) portal(m, c, C.door[0].w, std::min(4.4f, eave * .6f), !open);
        if (tw == "twin") {
          m.st = W_;  // porch with its own little gable
          const float y = basilica ? 5.32f : eave * .52f;
          const uint32_t v = m.vert({c - 3.6f, y - 1, .035f}, {0, 0, 1}, {0, 0});
          m.vert({c + 3.6f, y - 1, .035f}, {0, 0, 1}, {7, 0});
          m.vert({c, y + 3.4f, .035f}, {0, 0, 1}, {3.5f, 4});
          m.tri(v, v + 1, v + 2);
          m.st = S(0x5a6468, M_METAL, .6f, 0, .2f);
          for (float s : {-1.f, 1.f}) m.cyl({c + s * 3.7f, y - 1.1f, .15f}, {c, y + 3.5f, .15f}, .16f, .16f, 5, false);
        }
      }
      if (fine && !open && !fsa && !askin && !wesley && !mary && !grace && !calvary && !nelson && !pioneer) {
        m.st = S(0xa8a49a, M_STONE, .85f, 0, 1);
        for (int i = 0; i < 3; i++) m.bbox({c - 3 - i * .4f, 0, 0}, {c + 3 + i * .4f, .48f - i * .16f, .8f + i * .4f + (tw == "front" ? ts * 1.2f : 0)}, 16);
      }
      auto tower = [&](float z, float x) {  // z: across, x: its front
        const vec3 lo{x - 2 * ts, 0, z - ts}, hi{x, th, z + ts};
        sides(T.X, lo, hi, [&](MB q, float w, int s) {
          q.st = W_;
          flatWall(q, 0, w, 0, th);
          if (grace) return graceTower(q,w,th,s,trim,fine);
          if (fsa) {
            // Pairs of pale louvres, a circular opening and a tall
            // divided window below on the square buff brick tower.
            const float mid = w*.5f;
            for (float dx : {-.92f,.92f}) {
              arch(q,mid+dx,th-6.89f,1.52f,5.18f,.053f,trim);
              arch(q,mid+dx,th-6.73f,1.23f,4.78f,.092f,S(0x545550,M_PLAIN,.84f));
              q.st = S(0xacae9e,M_METAL,.74f);
              if (fine) for (int j=0; j<22; ++j)
                q.box({mid+dx,th-6.64f+.183f*j,.105f},{.615f,.061f,.062f});
            }
            for (float y : {8.85f,18.54f,th-7.62f,th-.57f}) {
              q.st = trim;
              q.box({mid,y,.043f},{mid+.12f,.122f,.22f});
            }
            disc(q,mid,20.95f,.94f,.071f,trim,24);
            disc(q,mid,20.95f,.72f,.111f,S(0xaba994,M_STONE,.84f),24);
            disc(q,mid,20.95f,.18f,.15f,S(0x383930,M_PLAIN,.81f),12);
            if (s!=1) lancet(q,mid,9.48f,2.31f,7.93f,trim,fine,bars);
            if (!s) {
              portal(q,mid,C.door[0].w,5.22f,!open);
              q.st = W_;
              q.quad({mid-2.63f,5.1f,.033f},{mid+2.63f,5.1f,.033f},{mid,8.24f,.033f},{mid,8.24f,.033f});
              for (float d : {-1.f,1.f}) {
                q.st = trim;
                strip(q,{mid,8.24f,.25f},{mid+d*2.63f,5.1f,.25f},{0,0,1},.23f);
              }
              disc(q,mid,6.82f,.38f,.22f,trim);
              disc(q,mid,6.82f,.25f,.26f,leaded());
              if (fine) askinSteps(q,mid,C.door[0].w,h.base,true);
            } else if (s>1) {
              for (float dx : {-.72f,.72f}) lancet(q,mid+dx,1.92f,1.04f,5.97f,trim,fine,bars);
            }
            q.st = cc;
            for (int j=-2; j<=2; ++j) {
              const float t = mid + j*1.22f;
              q.box({t,th+.32f,0},{.092f,.62f,.14f});
              q.cyl({t,th+.94f,0},{t,th+1.45f,0},.15f,.015f,5);
            }
            q.box({mid,th+.43f,0},{mid,.08f,.16f});
            return;
          }
          const float bel = std::min(th * .28f, ts * 3.2f);  // belfry
          if (mary) {
            maryFront(q, w * .5f, th, eave, h.base, C.door[0].w, W_, trim, cc, fine, true, s);
            return;
          }
          if (wesley) {
            wesleyWall(q, w * .5f, th, h.base, C.door[0].p.y, C.door[0].w, fine, s);
            return;
          }
          if (askin) {
            askinBelfry(q, w * .5f, th, trim, fine);
            if (!s) askinEntry(q, w * .5f, C.door[0].w, h.base, trim, fine);
            return;
          }
          if (k.has("metropolitan")) {
            // Metropolitan United. Each side has a single arched louvre
            // above three short lights and a narrow slit in the brickwork.
            const float c = w * .5f, sill = th - 11.8f;
            const Finish shade = S(0x281f20, M_PLAIN, .86f);
            arch(q, c, sill, 3.98f, 9.91f, .06f, trim);
            arch(q, c, sill, 3.38f, 9.51f, .14f, W_);
            arch(q, c, sill, 2.86f, 9.18f, .21f, shade);
            if (fine) {
              q.st = S(0x978775, M_WOOD, .77f);
              for (float y = .68f; y < 9; y += .238f) {
                const float d = std::max(0.f, y - 6.68f);
                const float r = sqrtf(2.86f * 2.86f - d * d) - 1.47f;
                flatWall(q, c - r, c + r, sill + y, sill + y + .118f, .24f);
              }
              for (int j = -5; j <= 5; ++j) {
                const float x = c + j * .62f;
                arch(q, x, th - 1.27f, .57f, .77f, .12f, trim);
                arch(q, x, th - 1.28f, .36f, .58f, .15f, shade);
              }
            }
            q.st = S(0x423838, M_STONE, .8f);
            for (float y : {6.3f, sill - 4.67f, sill - .33f, th - .31f})
              q.box({c, y, .1f}, {c + .13f, .155f, .26f});
            for (int i = -1; i <= 1; ++i) {
              arch(q, c + i * 1.5f, sill - 4.55f, .76f, 2.16f, .14f, shade);
              lancet(q, c + i * 1.67f, 6.65f, .72f, 3.85f, trim, fine);
            }
            arch(q, c, 12.04f, .37f, 3.01f, .14f, shade);
            if (!s || s == 3) portal(q, c, C.door[0].w, 4, true);
            return;
          }
          if (k.has("clock")) {  // St Paul's, one louvred opening above each dial
            const float x = w * .5f, base = th - bel - ts * .35f, width = ts * .74f;
            const Finish pale = S(bars ? bars : trimc, M_STONE, .8f);
            const Finish shadow = S(0x272526, M_PLAIN, .8f);
            if (fine) {
              // Closely spaced brick ribs rise behind the hood of the belfry.
              for (int i = -4; i <= 4; i++) {
                const float a = x + i * ts * .165f;
                arch(q, a, base, ts * .15f, bel + .78f, .045f, S(0x603b32, M_BRICK, .87f));
                q.st = W_;
                q.box({a - ts * .08f, base + bel * .51f, .05f}, {.055f, bel * .51f, .08f});
              }
            }
            arch(q, x, base - .12f, width + .78f, bel + .48f, .15f, shadow);
            arch(q, x, base, width + .54f, bel + .25f, .17f, W_);
            arch(q, x, base, width, bel, .19f, pale);
            for (float d : {-.22f, .22f})
              arch(q, x + width * d, base, width * .37f, bel - width * .52f, .21f, shadow);
            if (fine) {
              q.st = pale;
              for (float v = base + .14f; v < base + bel - width * .81f; v += .31f)
                flatWall(q, x - width * .43f, x + width * .43f, v, v + .072f, .24f);
              for (float d : {-.25f, 0.f, .25f}) {
                const float a = x + d * width, b = base + bel - width * (.28f + fabsf(d));
                disc(q, a, b, .27f, .23f, shadow, 8);
              }
            }
            const float y = th - bel - ts * 1.25f;
            q.st = trim;
            q.bbox({0, y - ts * .57f, 0}, {w, y - ts * .57f + .14f, .2f}, 16);
            q.box({x, base - .08f, .16f}, {width * .88f, .14f, .24f});
            const Finish face = S(0xe8e8e0, M_PLAIN, .6f, .02f);
            disc(q, x, y, ts * .44f, .08f, trim, 40);
            disc(q, x, y, ts * .395f, .1f, shadow, 40);
            disc(q, x, y, ts * .366f, .14f, face, 40);
            disc(q, x, y, ts * .244f, .15f, shadow, 36);
            disc(q, x, y, ts * .23f, .16f, face, 36);
            q.st = shadow;
            if (fine) romanHours(q, {x, y, .185f}, ts * .366f);
            clockHands(q, {x, y, .22f}, ts * .2f, ts * .27f, .115f);
            disc(q, x, y, .105f, .25f, shadow, 10);
          } else if (ts > 2.2f)
            for (float d : {-.24f, .24f}) {
              arch(q, w * (.5f + d), th - bel - ts * .35f, ts * .62f, bel, .07f, trim);
              arch(q, w * (.5f + d), th - bel - ts * .25f, ts * .42f, bel - .4f, .14f, S(0x1c1a1a, M_PLAIN, .9f));
            }
          else
            lancet(q, w * .5f, th - bel - ts * .3f, ts * .7f, bel, trim, fine);
          if (fine && tw == "twin" && k.has("rose")) {
            const float sill = th - bel - ts * .25f;
            q.st = S(0x666562, M_METAL, .68f);
            for (float d : {.26f, .74f})
              for (float y = sill + .35f; y < sill + bel - 2.1f; y += .49f)
                flatWall(q, w * d - .2f * ts, w * d + .2f * ts, y, y + .12f, .17f);
            for (int i = -2; i <= 2; i++) {
              const float x = w * .5f + i * 1.23f;
              arch(q, x, sill - 4.2f, 1.19f, 2.47f, .09f, trim);
              arch(q, x, sill - 4.15f, .82f, 2.03f, .15f, W_);
            }
            q.st = trim;
            for (float y : {sill - 4.48f, th * .26f})
              q.bbox({-.17f, y, 0}, {w + .17f, y + .27f, .24f}, 16);
            for (float d : {.28f, .72f})
              disc(q, w * d, th * .21f, .42f, .12f, trim, 12);
          }
          if (s < 1) {
            if (k.has("clock")) {
              const float c = w * .5f, y = th * .27f, h = th * .135f;
              for (float d : {-1.f, 1.f}) {
                q.st = trim;
                strip(q, {c, y + h + .96f, .21f}, {c + d * 1.49f, y + h - 1.14f, .21f}, {0, 0, 1}, .2f);
              }
              lancet(q, c, y, ts * .31f, h, trim, fine);
              q.st = trim;
              q.cyl({c, y + h + .78f, .22f}, {c, y + h + 1.42f, .22f}, .22f, .03f, 6);
            } else if (basilica) {
              arch(q, w * .5f, 9.26f, 4.23f, 6.8f, .061f, trim);
              for (float dx : {-.78f, .78f}) arch(q, w * .5f + dx, 9.7f, 1.21f, 4.06f, .13f, leaded());
              disc(q, w * .5f, 14.22f, .54f, .14f, leaded(), 12);
            } else lancet(q, w * .5f, th * .27f, ts * .75f, th * .22f, trim, fine, bars);
            portal(q, w * .5f, C.door[0].w, std::min(4.f, th * .15f), !open || tw != "front");
          } else
            lancet(q, w * .5f, th * .27f, ts * .6f, th * (k.has("clock") ? .15f : .2f), trim, fine);
          q.st = trim;
          for (float y : {th * .26f, th - bel - ts * .6f, th - .5f}) q.bbox({-.12f, y, 0}, {w + .12f, y + .3f, .16f}, 16);
          if (k.has("clock") && crown == "pin") {
            q.st = W_;
            merlons(q, w, th - .1f, ts * .16f);
            q.bbox({w * .5f - .19f, th - .52f, .08f}, {w * .5f + .19f, th + 1.06f, .47f});
            q.st = trim;
            q.cyl({w * .5f, th + 1.06f, .26f}, {w * .5f, th + 2.31f, .26f}, .24f, .04f, 8);
          } else if (basilica) {
            // A light open rail between the green pinnacles.
            q.st = trim;
            for (float y : {th, th + 1.08f})
              q.box({w * .5f, y, 0}, {w * .5f, .093f, .16f});
            for (int j = 1; j < 16; j++)
              q.box({w * j / 16, th + .53f, 0}, {.055f, .54f, .085f});
          } else if (crown == "battlement" || crown == "pin") q.st = crown == "pin" ? trim : W_, merlons(q, w, th - .1f, ts * .3f);
        });
        MB q = mb();
        q.X = T.X;
        const vec3 c{x - ts, th, z};
        for (float sx : {-1.f, 1.f})
          for (float sz : {-1.f, 1.f}) {  // corner buttresses, thinner higher up
            const vec3 e{c.x + sx * ts, 0, c.z + sz * ts};
            q.st = W_;
            const float w0 = ts * (wesley || grace ? .15f : .26f), w1 = ts * (wesley || grace ? .096f : .19f);
            q.bbox({e.x - w0, 0, e.z - w0}, {e.x + w0, th * .55f, e.z + w0}, 4);
            if (fine && (sx > 0 || !open)) lumpSolid(T.X, {e.x - w0, 0, e.z - w0}, {e.x + w0, th * .55f, e.z + w0});
            // Round corner shafts above the lower square buttresses at Metropolitan.
            const float shoulder = k.has("metropolitan") ? th - 11.9f : wesley ? th - 5.5f : th;
            q.bbox({e.x - w1, th * .55f, e.z - w1}, {e.x + w1, shoulder, e.z + w1}, 4);
            if (k.has("metropolitan")) {
              q.st = W_;
              q.cyl({e.x, th - 12, e.z}, {e.x, th + .78f, e.z}, .87f, .84f, 12);
              q.st = S(0x493732, M_STONE, .85f);
              for (float y : {th - 12.f, th - 4.43f, th + .68f})
                q.cyl({e.x, y, e.z}, {e.x, y + .24f, e.z}, .94f, .94f, 12);
              q.st = S(0x767678, M_METAL, .68f);
              q.cyl({e.x, th + .91f, e.z}, {e.x, th + 4.75f, e.z}, 1.07f, .085f, 10);
              q.st = cc;
              q.ball({e.x, th + 4.81f, e.z}, {.17f, .24f, .17f}, 6, 4);
              continue;
            }
            if (fsa) {
              q.st = trim;
              for (float y : {1.1f,8.85f,th*.55f,th-7.62f,th-.57f}) {
                const float r = (y <= th*.55f ? w0 : w1) + .043f;
                q.box({e.x,y,e.z},{r,.11f,r});
              }
              pinnacle(T.X,{e.x,th-.28f,e.z},w1*.85f,4.46f,W_,cc);
              continue;
            }
            if (mary) {
              q.st = trim;
              for (float y : {6.48f, th * .55f, th - 8.12f, th - .45f}) {
                const float r = (y <= th * .55f ? w0 : w1) + .039f;
                q.box({e.x, y, e.z}, {r, .099f, r});
              }
              pinnacle(T.X, {e.x, th - .33f, e.z}, w1 * .78f, 4.16f, W_, cc);
              continue;
            }
            if (wesley) {
              q.st = trim;
              for (float y : {1.2f, 6.25f, th * .55f, shoulder}) {
                const float t = (y <= th * .55f ? w0 : w1) + .025f;
                q.box({e.x, y, e.z}, {t, .102f, t});
              }
              q.st = W_;
              const vec3 cap{e.x - sx * w1, th, e.z - sz * w1};
              q.box(cap, {w1, .55f, w1});
              q.st = cc;
              q.cyl(cap + vec3{0, .55f, 0}, cap + vec3{0, sh, 0}, w1 * 1.54f, .035f, 4);
              continue;
            }
            if (k.has("clock") && crown == "pin") {
              q.st = trim;
              q.box({e.x, th * .55f, e.z}, {w0 + .045f, .1f, w0 + .045f});
              q.st = W_;
              const vec3 lower{e.x + sx * w1, th * .55f, e.z + sz * w1};
              q.cyl(lower, lower + vec3{0, 2.3f, 0}, .31f, .31f, 8);
              q.st = trim;
              q.cyl(lower + vec3{0, 2.3f, 0}, lower + vec3{0, 3.95f, 0}, .37f, .03f, 8);
              q.st = W_;
              // St Paul's has tall slender corner pinnacles with pale bands.
              const float cap = th + sh * .66f;
              q.bbox({e.x - .37f, th - .1f, e.z - .37f}, {e.x + .37f, cap, e.z + .37f}, 4);
              q.st = trim;
              for (float y : {th, cap - .35f, cap})
                q.cyl({e.x, y, e.z}, {e.x, y + .16f, e.z}, .54f, .54f, 8);
              const float tip = th + sh + 2.25f;
              q.st = S(0x686259, M_STONE, .83f);
              q.cyl({e.x, cap + .16f, e.z}, {e.x, tip, e.z}, .42f, .055f, 8);
              if (fine) for (int i = 0; i < 6; i++) {
                const float y = cap + .43f + i * (tip - cap - .72f) / 5, r = .47f - .055f * i;
                q.st = trim;
                q.cyl({e.x, y, e.z}, {e.x, y + .11f, e.z}, r, r, 8);
                for (int j = 0; j < 4; j++) {
                  const vec3 a{e.x + r * cosf(j * PI / 2), y, e.z + r * sinf(j * PI / 2)};
                  q.cyl(a, a + vec3{0, .27f, 0}, .091f, .016f, 5);
                }
              }
            } else if (basilica) {
              q.st = trim;
              for (float y : {9.25f, 13.47f, th * .55f, th - 9.85f, th - 5.21f, th - .27f}) {
                const float r = (y <= th * .55f ? w0 : w1) + .055f;
                q.box({e.x, y, e.z}, {r, .115f, r});
              }
              q.st = W_;
              q.box({e.x, th + .84f, e.z}, {w1, .85f, w1});
              q.st = trim;
              q.box({e.x, th + 1.78f, e.z}, {w1 + .065f, .13f, w1 + .065f});
              q.st = S(0x518979, M_METAL, .66f);
              const vec3 start{e.x, th + 1.91f, e.z};
              q.cyl(start, {e.x, th + sh, e.z}, .78f, .042f, 8);
              if (fine) for (int i = 0; i < 6; i++) {
                const float y = .42f + i * .79f, r = .83f - i * .116f;
                q.cyl(start + vec3{0, y, 0}, start + vec3{0, y + .14f, 0}, r, r, 8);
              }
            } else if (askin) {
              pinnacle(T.X, {e.x, th - .1f, e.z}, w1, 6.24f, W_, cc);
            } else if (crown == "pin" || crown == "spire")
              pinnacle(T.X, {e.x, th - .1f, e.z}, w1, crown == "pin" ? sh : ts * 1.2f, W_, crown == "pin" ? cc : trim);
          }
        q.st = roof;
        q.quad({c.x - ts, th - .2f, c.z + ts}, {c.x + ts, th - .2f, c.z + ts}, {c.x + ts, th - .2f, c.z - ts}, {c.x - ts, th - .2f, c.z - ts});
        q.st = cc;
        if (crown == "spire") q.cyl(c - vec3{0, .2f, 0}, c + vec3{0, sh, 0}, ts * .98f, .06f, 8, false);
        if (mary) {
          q.box(c + vec3{0, sh + .7f, 0}, {.087f, 1.13f, .087f});
          q.box(c + vec3{0, sh + 1.21f, 0}, {.084f, .085f, .69f});
        }
        if (crown == "pyramid") {
          MB p = mb();
          p.X = T.X * mTrans(c) * mYaw(PI / 4);
          p.st = k.has("metropolitan") ? S(0x504947, M_ROOF, .88f) : cc;
          p.cyl({0, -.1f, 0}, {0, sh, 0}, ts * 1.55f, .05f, 4, false);
          if (k.has("metropolitan")) {
            p.st = S(0x423e3e, M_METAL, .67f);
            p.cyl({0, sh - .71f, 0}, {0, sh + .07f, 0}, .44f, .14f, 8);
            p.ball({0, sh + .16f, 0}, {.155f, .21f, .155f}, 8, 5);
            if (fine) for (int i = 0; i < 4; ++i) {
              const float a = i * PI / 2;
              p.cyl({ts * 1.55f * cosf(a), -.1f, ts * 1.55f * sinf(a)}, {0, sh, 0}, .094f, .066f, 6);
            }
          }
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
      m.bbox({w * .22f, th - 2.2f, -1.4f}, {w * .78f, th - .1f, -.05f}, 0);
      // The lantern has an open brick arch on each face.
      m.st = W_;
      const float radius = w * .28f;
      const auto soffit = [&](int j) {
        const float t = j * PI / 12;
        return vec3{w * .5f - radius * cosf(t), th - 3.85f + 1.22f * sinf(t), 0};
      };
      for (int j = 0; j < 12; j++) {
        const vec3 l = soffit(j), r = soffit(j + 1), depth{0, 0, -1.18f};
        const vec3 u{l.x, th - 2.2f, 0}, v{r.x, th - 2.2f, 0};
        m.quad(l, r, v, u);
        m.quad(r + depth, l + depth, u + depth, v + depth);
        m.quad(l, l + depth, r + depth, r);
      }
      if (s == 0) {
        disc(m, w * .5f, th * .53f, ts * .52f, .1f, S(0x18181a, M_METAL, .5f), 26);
        disc(m, w * .5f, th * .53f, ts * .46f, .17f, S(0xf0ece0, M_PLAIN, .5f, .05f), 26);
        disc(m, w * .5f, th * .53f, ts * .26f, .24f, S(0x18181a, M_METAL, .5f), 22);
        disc(m, w * .5f, th * .53f, ts * .22f, .3f, S(0xe0b040, M_PLAIN, .5f, .05f), 20);
        const vec3 centre{w * .5f, th * .53f, .34f}, n{0, 0, 1};
        m.st = S(0x18181a, M_METAL, .48f);
        for (int i = 0; i < 12; i++) {
          const vec3 d{ts * cosf(i * TAU / 12), ts * sinf(i * TAU / 12), 0};
          strip(m, centre + d * .31f, centre + d * .42f, n, i % 3 ? .085f : .14f);
        }
        clockHands(m, centre + n * .02f, ts * .30f, ts * .37f, .15f);
        disc(m, centre.x, centre.y, .11f, .39f, m.st, 10);
        lettering(m, k, w * .5f, th * .31f, w * .92f, .16f, .1f);
        glassWall(m, w * .22f, w * .78f, 0, th * .28f, -.4f, 2, 0, 3.6f, 1);
        if (fine) {
          m.st = S(0x343434, M_METAL, .5f);
          for (int i = -1; i <= 1; i++) m.box({w * .5f + i * 1.17f, 1.26f, -.24f}, {.055f, 1.26f, .09f});
          m.box({w * .5f, 2.5f, -.24f}, {1.23f, .07f, .09f});
          for (float dx : {-.19f, .19f}) m.box({w * .5f + dx, 1.14f, -.07f}, {.045f, .3f, .08f});
        }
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
  static void roofFlag(MB &m, float mast) {
    m.st = S(0x838781, M_METAL, .42f);
    m.cyl({0, 0, 0}, {0, mast, 0}, .09f, .05f, 6, false);
    const auto edge = [&](float x) { return vec3{x, mast - .14f - .06f * x, .26f * sinf(3 * x)}; };
    const vec3 v{0, 1.8f, 0};
    for (int j = 0; j < 8; j++) {
      const vec3 a = edge(j * .45f), b = edge((j + 1) * .45f);
      m.st = S(j < 2 || j >= 6 ? 0xc02426 : 0xeeeae2, M_CLOTH, .85f);
      m.quad(a - v, b - v, b, a), m.quad(b - v, a - v, a, b);
    }
    // A maple leaf on both faces. Interpolate on the flat panels, not on the sine curve.
    m.st = S(0xc02426, M_CLOTH, .85f);
    for (float face : {-.016f, .016f}) {
      const auto point = [&](float dx, float dy) {
        const float u = (1.8f + dx) / .45f;
        const int i = (int)u;
        return lerp(edge(i * .45f), edge((i + 1) * .45f), u - i) + vec3{0, dy - .9f, face};
      };
      mapleOnCloth(m, face, point);
    }
  }
  // London station: the name of the city over the entrance and on the tower. No railway's mark.
  static void railSign(MB &m, float x, float y, float z, float w) {
    m.st = S(0x25242b, M_PLAIN, .65f);
    m.box({x, y, z - .045f}, {w * .5f, w * .215f, .05f});
    shopName(m, "LONDON", 0, x, y + .045f * w, z + .034f, .84f * w, .2f * w, 0xf5f4ed);
    shopName(m, "STATION", 0, x, y - .115f * w, z + .034f, .6f * w, .1f * w, 0xffbb16, .13f, false);
  }
  // station: one long low roof, a dark entrance, a square tower with a wide pyramid roof. th ts, tz (how far right of the middle the tower is)
  void townStation(const TownHouse &h, const TownLook &k, bool fine) {
    const TownFront T = townFront(h, k);
    const bool via = k.is("sign", "VIA");
    const unsigned dark = k.ink("wall", via ? 0x292830 : 0x3c4044), pale = k.ink("trim", 0xb8b4a8);
    const float H = h.H, th = k.num("th", 17), ts = k.num("ts", 3.6f), tz = k.num("tz", 0);
    const Finish roof = S(k.ink("roofcol", 0xa8b0b0), M_METAL, .5f, 0, .3f), D = S(dark, via ? M_PLAIN : M_METAL, .5f, 0, .1f), P = S(pale, M_PLAIN, .8f);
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
          m.st = via ? P : D;
          m.bbox({i * w / n - .3f, 0, 0}, {i * w / n + .3f, H, .28f}, 16);
        }
    });
    townRoof(h, CURB + H, roof);
    const mat4 Q = T.X * mYaw(PI / 2);
    if (via) {
      // The curved silver canopy runs from one end to the other with narrow standing seams.
      MB m = on(T.X, {T.a, 0, T.b}, {1, 0, 0});
      const float w = 2 * T.b;
      const auto edge = [&](float x, int j) {
        const float a = j * PI / 16;
        return vec3{x, H + 2.47f * sinf(a), -2.1f + 3.4f * cosf(a)};
      };
      m.st = S(0xb9bcc0, M_PLAIN, .54f);
      for (int j = 0; j < 8; j++) {
        m.quad(edge(0, j), edge(w, j), edge(w, j + 1), edge(0, j + 1));
        for (float x : {0.f, w}) m.quad({x, H, -2.1f}, edge(x, j), edge(x, j + 1), edge(x, j + 1));
      }
      if (fine) {
        m.st = S(0x737680, M_PLAIN, .62f);
        for (float x = .1f; x < w; x += .75f)
          for (int j = 0; j < 8; j++)
            m.cyl(edge(x, j), edge(x, j + 1), .026f, .026f, 4, false);
      }
      m.st = D;
      m.bbox({0, H - .6f, -.1f}, {w, H + .06f, 1.36f}, 0);
      shopName(m, "205", 0, 1.33f, H - .26f, 1.39f, 1.15f, .43f, 0xffffff);
      lump(T.X, {T.a - 12, H, tz + ts}, {T.a - 3, H + 5.8f, T.b}, D);
      glassWall(m, .66f, T.b - tz - ts - .62f, H + 2.34f, H + 4.04f, -2.91f, 3, H + 2, 2.5f, 2);
    } else ridge(Q, -T.b, T.b, -(T.a - 7), 7, H, 2.6f, roof, D, 1.2f);  // over the front, along the street
    lump(T.X, {T.a - 1, 0, tz + ts + 1}, {T.a + 2.6f, H + (via ? 2.6f : 1.6f), tz + ts + 9}, D);
    {
      MB m = on(T.X, {T.a + 2.6f, 0, tz + ts + 9}, {1, 0, 0});
      if (via) {
        m.st = S(0x542f26, M_WOOD, .8f);
        flatWall(m, 1.58f, 6.42f, 0, 5.95f, .035f);
        glassWall(m, 2.12f, 5.88f, .03f, 2.74f, .08f, 3, 0, 3, 8);
        m.st = D;
        m.bbox({1.45f, 2.68f, .04f}, {6.55f, 3.38f, .58f}, 16);
        for (float x : {2.12f, 3.06f, 4.f, 4.94f, 5.88f})
          m.box({x, 1.35f, .12f}, {.04f, 1.35f, .05f});
        railSign(m, 4, 7.1f, .1f, 1.75f);
        const Type &t = tType[8];
        const float size = 4.35f / std::max(1.f, typeW(t, "Entrance/Entree", 1));
        typeSet(m, t, "Entrance/Entree", 4, 3.03f, .61f, size, 0xf8f6ee, .13f);
        const float x = 4 + 2.175f - 1.5f * typeW(t, "e", size);
        m.st = S(0xf8f6ee, M_PLAIN, .8f);
        strip(m, {x - .036f, 3.17f, .63f}, {x + .04f, 3.25f, .63f}, {0, 0, 1}, .026f);
      } else {
        m.st = S(0x7a3a28, M_BRICK, .9f, 0, .5f);
        flatWall(m, 2, 6, 3, H, .06f);
        glassWall(m, 1.4f, 6.6f, 0, 3, .1f, 2, 0, 3.4f, 3);
      }
    }
    sides(T.X, {T.a - 2 * ts - 2, 0, tz - ts}, {T.a - 2, th, tz + ts}, [&](MB m, float w, int s) {
      if (via) {
        m.st = P;
        flatWall(m, 0, w, 0, th);
        m.st = D;
        for (float x : {0.f, w - 1.47f}) m.bbox({x, H, 0}, {x + 1.47f, th - 1.66f, .43f}, 16);
        glassWall(m, 1.47f, w - 1.47f, H + 2.3f, H + 4.1f, .04f, 3, H + 2, 2.5f, 4);
        for (int j = -1; j <= 1; ++j) {
          const float x = w * .5f + j * 1.63f;
          m.st = D;
          flatWall(m, x - .32f, x + .32f, th - 6.83f, th - 6.18f, .08f);
        }
        if (s != 1) railSign(m, w * .5f, th - 4.34f, .57f, w * .74f);
        return;
      }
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
    if (via) {
      m.X = T.X * mTrans({T.a - 2 - ts, th + ts * .71f, tz}) * mYaw(PI / 2);
      roofFlag(m, 5.65f);
    } else m.cyl({0, th + ts * .7f, 0}, {0, th + ts + 3, 0}, .07f, .05f, 6);
    if (fine) townSolid(h, 0, CURB + H), lumpSolid(T.X, {T.a - 2 * ts - 2, 0, tz - ts}, {T.a - 2, th, tz + ts}), lumpSolid(T.X, {T.a - 1, 0, tz + ts + 1}, {T.a + 2.6f, H + (via ? 2.6f : 1.6f), tz + ts + 9}, SF_METAL);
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
  // Walls, floor and what stands in it. zf: the south wall in the frame of the building.
  void shedRoom(const mat4 &X, float zf, float base, bool fine) {
    const float a = SHED_X - SHED_IN, b = SHED_X + SHED_IN, w = SHED_W * .5f, zb = zf - SHED_DEEP, top = 2.62f;
    const Finish block = S(0xb9b5a8, M_STONE, .92f, 0, .43f), slab = S(0x8d8a82, M_SIDEWALK, .85f), steel = S(0x5a5e60, M_METAL, .5f, 0, .3f);
    MB m = mb();
    m.X = X;
    m.st = block;
    m.quad({a, 0, zf}, {a, 0, zb}, {a, top, zb}, {a, top, zf}), m.quad({b, 0, zb}, {b, 0, zf}, {b, top, zf}, {b, top, zb});
    m.quad({a, 0, zb}, {b, 0, zb}, {b, top, zb}, {a, top, zb});
    for (float s : {-1.f, 1.f}) {  // beside the doorway, from inside and in its reveal
      const float in = SHED_X + s * w, out = SHED_X + s * SHED_IN, z = zf - .24f;
      s < 0 ? m.quad({in, 0, z}, {out, 0, z}, {out, top, z}, {in, top, z}) : m.quad({out, 0, z}, {in, 0, z}, {in, top, z}, {out, top, z});
      s < 0 ? m.quad({in, 0, zf}, {in, 0, z}, {in, SHED_H, z}, {in, SHED_H, zf}) : m.quad({in, 0, z}, {in, 0, zf}, {in, SHED_H, zf}, {in, SHED_H, z});
    }
    m.quad({SHED_X + w, SHED_H, zf - .24f}, {SHED_X - w, SHED_H, zf - .24f}, {SHED_X - w, top, zf - .24f}, {SHED_X + w, top, zf - .24f});
    m.quad({SHED_X - w, SHED_H, zf - .24f}, {SHED_X + w, SHED_H, zf - .24f}, {SHED_X + w, SHED_H, zf}, {SHED_X - w, SHED_H, zf});
    m.st = S(0xa8a59b, M_PLAIN, .9f);
    m.quad({a, top, zb}, {b, top, zb}, {b, top, zf}, {a, top, zf});
    const auto paved = [&](float x0, float x1, float z0, float z1) {  // concrete that lies on the land as it falls
      MB g = mb();
      g.st = slab;
      const int nx = (int)ceilf(x1 - x0), nz = (int)ceilf(z1 - z0);
      const auto P = [&](int i, int j) {
        vec3 p = xform(X, {lerp(x0, x1, (float)i / nx), 0, lerp(z0, z1, (float)j / nz)});
        p.y = CURB + gTown.lift(p.x, p.z) - base + .02f;
        return p;
      };
      for (int i = 0; i < nx; i++)
        for (int j = 0; j < nz; j++) g.quad(P(i, j + 1), P(i + 1, j + 1), P(i + 1, j), P(i, j));
    };
    paved(a, b, zb, zf), paved(SHED_X - w - .5f, SHED_X + w + .5f, zf, zf + 2.6f);
    lump(X, {SHED_X - w - .09f, 0, zf - .02f}, {SHED_X - w, SHED_H + .09f, zf + .05f}, steel, 0), lump(X, {SHED_X + w, 0, zf - .02f}, {SHED_X + w + .09f, SHED_H + .09f, zf + .05f}, steel, 0);
    lump(X, {SHED_X - w, SHED_H, zf - .02f}, {SHED_X + w, SHED_H + .09f, zf + .05f}, steel, 0);
    if (!fine) return;
    lumpSolid(X, {SHED_X - w, 0, zf - .08f}, {SHED_X + w, SHED_H, zf + .08f}, SF_METAL);  // the leaf, moved by garage.h
    // a shelf at the back with cans, a peg rail with rakes, a shovel and a hose, two bins, bags of salt
    const Finish wood = S(0x9a7a50, M_WOOD, .8f), green = S(0x2f6a40, M_PLAIN, .6f);
    for (float y : {1.35f, 1.80f}) lump(X, {a + .1f, y, zb}, {b - .1f, y + .03f, zb + .32f}, wood, 0);
    static const unsigned can[] = {0xb03028, 0xd8d4c8, 0x2a5a8a, 0x5a5e60, 0xd8a020, 0x3a6a44};
    for (int i = 0; i < 9; i++) {
      const float x = a + .32f + i * .34f, y = i % 3 == 2 ? 1.83f : 1.38f, r = .07f + .015f * (i % 3);
      m.st = S(can[i * 5 % 6], M_PLAIN, .5f), m.cyl({x, y, zb + .16f}, {x, y + .16f + .04f * (i % 2), zb + .16f}, r, r, 10);
    }
    for (int i = 0; i < 2; i++) {
      const vec3 q{b - .36f, 0, zb + .40f + i * .70f};
      m.st = S(i ? 0x2a4a7a : 0x26282a, M_PLAIN, .6f), m.cyl(q + vec3{0, .02f, 0}, q + vec3{0, .82f, 0}, .23f, .29f, 14, true);
      m.st = S(0x1a1b1c, M_PLAIN, .7f), m.cyl(q + vec3{0, .82f, 0}, q + vec3{0, .87f, 0}, .31f, .30f, 14, true);
    }
    lumpSolid(X, {b - .68f, 0, zb}, {b, .87f, zb + 1.4f}, SF_METAL);
    const float r = a + .05f;  // along the wall to the left of who looks in: rake, shovel, broom, rake
    lump(X, {a, 1.62f, zb + .9f}, {a + .03f, 1.70f, zf - .7f}, wood, 0);
    for (int i = 0; i < 4; i++) {
      const float z = zb + 1.15f + i * .48f;
      m.st = S(0xb08a54, M_WOOD, .7f), m.cyl({r, .28f, z}, {r, 1.78f, z}, .014f, .014f, 6);
      if (i == 1) m.st = steel, m.box({r + .01f, .19f, z}, {.012f, .15f, .10f});
      else if (i == 2) m.st = S(0xc8a848, M_CLOTH, .9f), m.box({r, .20f, z}, {.03f, .09f, .17f});
      else {
        m.st = i ? S(0x8a2a22, M_PLAIN, .6f) : green;
        for (int t = -4; t < 5; t++) m.cyl({r, .32f, z + t * .008f}, {r + .03f, .06f, z + t * .042f}, .005f, .004f, 4, false);
      }
    }
    m.st = green;  // the hose on its hook
    for (int c = 0; c < 4; c++)
      for (int i = 0; i < 20; i++) {
        const float u = TAU * i / 20, v = TAU * (i + 1) / 20, R_ = .24f - .012f * (c % 2);
        m.cyl({b - .05f - c * .026f, 1.35f + R_ * sinf(u), zf - 1.5f + R_ * cosf(u)}, {b - .05f - c * .026f, 1.35f + R_ * sinf(v), zf - 1.5f + R_ * cosf(v)}, .014f, .014f, 5, false);
      }
    for (int i = 0; i < 3; i++) m.st = S(0xd8d4c4, M_CLOTH, .9f), m.roundBox({a + .55f + i * .02f, .09f + i * .15f, zb + .42f}, {.34f, .075f, .20f}, .05f);
    lumpSolid(X, {a, 0, zb}, {a + .95f, .5f, zb + .65f}, SF_CONCRETE);
    lump(X, {SHED_X - .5f, top - .06f, zb + 1.9f}, {SHED_X + .5f, top - .01f, zb + 2.05f}, S(0xf4f6ff, M_GLOW, .5f, .35f), 0);
  }
  void townShell(const TownHouse &h, const TownLook &k, bool fine) {
    const TownFront T = townFront(h, k);
    const float R = k.num("r", 11), L = std::min(T.a * 1.7f, 14.f), y0 = 1.2f, H = h.H;
    const Finish W_ = townMat(k, k.ink("wall", 0xcfae68), "brick"), C = S(k.ink("roofcol", 0x5a4632), M_METAL, .7f, 0, .1f), I = S(0xb8a488, M_PLAIN, .9f), B_ = S(0x8a4a2c, M_BRICK, .9f, 0, .5f);
    const float x1 = T.a;
    const Finish base = S(0x948576, M_STONE, .85f, 0, .43f), cap = S(0x777979, M_METAL, .58f);
    const Finish sash = S(0xd9d6c7, M_PLAIN, .63f), pane = S(0x354b48, M_PLAIN, .18f);
    for (float s : {-1.f, 1.f}) {
      const float z0 = s > 0 ? R * .9f : -T.b, z1 = s > 0 ? T.b : -R * .9f;
      const bool cart = s > 0 && shed();
      const float dl = SHED_X + T.a - 1 - SHED_W * .5f, dr = dl + SHED_W;  // the doorway along its wall
      sides(T.X, {-T.a + 1, 0, z0}, {x1 - 3.5f, H, z1}, [&](MB m, float w, int q) {
        const bool open = cart && q == 2;
        m.st = W_;
        if (open) flatWall(m, 0, dl, 0, H), flatWall(m, dl, dr, SHED_H, H), flatWall(m, dr, w, 0, H);
        else flatWall(m, 0, w, 0, H);
        m.st = B_;
        for (float y : {1.f, H * .55f, H - .6f})
          if (open && y < SHED_H) m.bbox({0, y, 0}, {dl - .09f, y + .3f, .05f}, 16), m.bbox({dr + .09f, y, 0}, {w, y + .3f, .05f}, 16);
          else m.bbox({0, y, 0}, {w, y + .3f, .05f}, 16);
        glassWall(m, w * .15f, w * .85f, H * .62f, H * .85f, .08f, 2, 0, 3, 3);
      });
      lump(T.X, {-T.a + .6f, H, z0 - .4f}, {x1 - 3, H + .35f, z1 + .4f}, S(0x45372f, M_METAL, .6f));
      if (cart) shedRoom(T.X, z1, h.base, fine);
      if (fine && !cart) lumpSolid(T.X, {-T.a + 1, 0, z0}, {x1 - 3.5f, H, z1});
      if (fine && cart) {  // round the room
        const float a = SHED_X - SHED_IN, b = SHED_X + SHED_IN, w = SHED_W * .5f, zb = z1 - SHED_DEEP;
        lumpSolid(T.X, {-T.a + 1, 0, z0}, {x1 - 3.5f, H, zb});
        lumpSolid(T.X, {-T.a + 1, 0, zb}, {a, H, z1}), lumpSolid(T.X, {b, 0, zb}, {x1 - 3.5f, H, z1});
        lumpSolid(T.X, {a, 2.62f, zb}, {b, H, z1});
        lumpSolid(T.X, {a, 0, z1 - .24f}, {SHED_X - w, 2.62f, z1}), lumpSolid(T.X, {SHED_X + w, 0, z1 - .24f}, {b, 2.62f, z1});
        lumpSolid(T.X, {SHED_X - w, SHED_H, z1 - .24f}, {SHED_X + w, 2.62f, z1});
      }
      MB m = mb();
      m.X = T.X;
      const vec3 c{x1 - 3.2f, 0, s * (R + 1.2f)};
      m.st = W_;
      m.cyl(c, c + vec3{0, H + 1, 0}, 3.2f, 3.2f, 18, true);
      m.st = B_;
      for (float y : {H * .59f, H * .79f, H + .77f}) m.cyl(c + vec3{0, y, 0}, c + vec3{0, y + .19f, 0}, 3.24f, 3.24f, 18, false);
      m.st = base;
      m.cyl(c, c + vec3{0, y0, 0}, 3.32f, 3.32f, 18, false);
      m.st = cap;
      m.cyl(c + vec3{0, y0 - .16f, 0}, c + vec3{0, y0, 0}, 3.34f, 3.34f, 18, true);
      // Pair of white-framed lights at the crown of each round wing.
      for (float side : {-.5f, .5f}) {
        const vec3 n{.984808f, 0, side * .347296f};
        MB o = on(T.X, c + n * 3.23f, n);
        o.st = sash;
        o.box({0, H * .90f, 0}, {.54f, .40f, .048f});
        o.st = pane;
        o.box({0, H * .90f, .055f}, {.45f, .31f, .018f});
      }
      if (fine) {
        const vec3 q = T.at(c.x, 0, c.z);
        solid(SOL_CYL, {q.x, 0, q.z}, {3.2f, 0, 3.2f}, 0, 0, H + 1, H + 1, SF_BRICK);
      }
    }
    lump(T.X, {x1 - L, 0, -R}, {x1 - 1, y0, R}, base);
    lump(T.X, {x1 - L, y0 - .14f, -R}, {x1 - .91f, y0 + .012f, R}, cap);
    if (fine) lumpSolid(T.X, {x1 - L, 0, -R}, {x1 - 1, y0, R}, SF_WOOD), lumpSolid(T.X, {x1 - L - .5f, 0, -R}, {x1 - L + .6f, R, R});
    MB m = mb();
    m.X = T.X;
    const int N = 36, K = 5;
    // Back of the stage. Keep the opening clear when the folding gates are away.
    MB stage = on(T.X, {x1 - 1 - L, y0, 0}, {1, 0, 0});
    const float back = R * .58f;
    if (fine) {
      stage.st = C;
      stage.bbox({-back * .92f, 3.15f, .035f}, {back * .92f, 3.56f, .19f}, 16);
      for (float side : {-1.f, 1.f}) {
        stage.st = C;
        stage.box({side * .52f * back, 1.18f, .06f}, {.71f, 1.18f, .05f});
        stage.st = S(0x5a4334, M_PLAIN, .7f);
        stage.box({side * .52f * back, 1.12f, .13f}, {.60f, 1.12f, .03f});
      }
      stage.st = C;
      stage.box({0, .5f * back + 1.65f, .12f}, {.12f, .5f * back - 1.65f, .04f});
    }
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
      if (fine) {
        // Narrow folded ribs across the bronze rim and a dark ring behind the stage.
        const vec3 edge{.72f, 0, 0}, inset{.04f, 0, 0};
        for (int j = 0; j < 3; ++j) {
          const auto rib = [&](float r) { return lerp(p(i, 0, r), p(i + 1, 0, r), j / 3.f) + edge; };
          m.cyl(rib(-.08f), rib(1.3f), .029f, .029f, 4, false);
        }
        m.quad(p(i, K, 0) + inset, p(i + 1, K, 0) + inset, p(i + 1, K, -1.4f) + inset, p(i, K, -1.4f) + inset);
      }
      m.st = W_;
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
  // Labatt Park, behind home plate. A three-part steel screen leans
  // out over the field. The middle span rises above the two wings.
  void labattStand(bool fine) {
    MB m = facade({-786.74f,CURB,-6.3f},{.1891f,0,-.98196f},{.98196f,0,.1891f});
    const Finish steel = S(0x283838,M_METAL,.55f);
    const auto beam = [&](vec3 a, vec3 b, float w) {
      m.st = steel;
      strut(m,a,b,w,w);
    };
    for (int j=-1;j<=1;j++) {
      const float l = j<0 ? -14.f : j>0 ? 7.f : -7.f, r = j<0 ? -7.f : j>0 ? 14.f : 7.f;
      const int n = j ? 4 : 8;
      const auto node = [&](int i,int row) {
        const float u = i/(float)n;
        const float h = row==0 ? 0.f : row==1 ? 2.58f : row==2 ? 4.8f : (j ? 4.8f : 7.03f)+u*(1-u)*(j ? 2.3f : 4.6f);
        return vec3{lerp(l,r,u),7.27f+h,.61f+.42f*h};
      };
      for (int i=0;i<=n;i++) {
        const vec3 a=node(i,0), b=node(i,3);
        if (!j || (i && i<n)) {
          beam(a,b,i%2 ? .041f : .093f);
          if (i%4==0) beam({a.x,7.27f,-4.94f},node(i,2),.089f);
        }
        if (!i) continue;
        // The wire net all but disappears against the sky. Draw the
        // lattice and cables without a heavy chain-link panel.
        for (int row=1;row<=3;row++) {
          if (j && row==2) continue;
          const vec3 p=node(i-1,row), q=node(i,row);
          beam(p,q,row==3 ? .109f : .069f);
          const int prev = j && row==3 ? 1 : row-1;
          if (row==1 || (prev==1 && i%2)) beam(node(i-1,prev),q,.048f);
          if (row==1 || (prev==1 && !(i%2))) beam(node(i,prev),p,.048f);
        }
      }
    }
    // Leave walks at the centre and sides of the press box. The north
    // block starts farther back to clear the offset canopy post.
    const auto block = [&](float x0,float x1,float front,int rows) {
      const float mid=(x0+x1)*.5f, half=(x1-x0)*.5f-.16f;
      const int gaps=(int)ceilf(half);
      for (int j=0;j<rows;j++) {
        const float y=2.2f+j*.259f, z=front-j*.91f;
        if (j) {
          const vec3 a{x0,2.17f,z-.91f}, b{x1,y,z};
          m.st=S(0x575652,M_WOOD,.8f);
          m.bbox(a,b);
          if (fine) hold(m,a,b,SF_WOOD,false);
        }
        m.st=S(j%3 ? 0x795747 : 0x886757,M_WOOD,.8f);
        m.box({mid,y+.321f,z-.595f},{half,.046f,.195f});
        if (fine) for (int i=0;i<=gaps;i++)
          m.box({lerp(x0+.51f,x1-.51f,i/(float)gaps),y+.139f,z-.59f},{.038f,.14f,.161f});
      }
    };
    block(-20.15f,-14.1f,-1.45f,10);
    block(-12.8f,-.62f,-1.45f,10);
    block(.62f,12.8f,-1.45f,10);
    block(14.1f,22.6f,-2.17f,9);
    m.st=S(0x604c45,M_BRICK,.77f);
    m.box({0,5.66f,-12.86f},{8.32f,1.04f,1.41f});
    if (fine) hold(m,{-8.32f,4.62f,-14.27f},{8.32f,6.7f,-11.45f},SF_CONCRETE,false);
    m.st=S(0x384451,M_METAL,.33f);
    for (int i=-5;i<=5;i++) {
      const float x=i*1.51f;
      flatWall(m,x-.71f,x+.71f,5.04f,6.44f,-11.42f);
      m.st=S(0xbcb6a7,M_METAL,.66f);
      m.box({x+.744f,5.73f,-11.37f},{.036f,.74f,.046f});
      m.st=S(0x384451,M_METAL,.33f);
    }
    m.st=S(0xa39a89,M_METAL,.58f);
    m.box({0,5.f,-11.42f},{8.31f,.071f,.14f});
    m.box({0,6.47f,-11.42f},{8.31f,.071f,.14f});
    m.box({0,5.73f,-11.36f},{8.31f,.029f,.043f});
    for (const vec2 p : {vec2{-14.18f,-.12f},vec2{-8.85f,.07f},vec2{0,0},
                         vec2{10.79f,-.04f},vec2{17.92f,-1.62f}}) {
      for (float s : {-1.f,1.f})
        beam({p.x,5.62f,p.y},{p.x+s*1.15f,6.71f,p.y},.165f);
    }
  }
  // Two bench rows on each terrace. Keep the centre and end aisles clear.
  void ballBenches(const TownHouse &h, bool fine) {
    if (h.p.size()!=4) return;
    vec2 a{},b{};
    float best=1.e6f;
    for (int i=0;i<4;i++) {
      const vec2 u=h.p[i], v=h.p[(i+1)%4];
      if (len(v-u)<20) continue;
      const float d=len((u+v)*.5f-vec2{-752,-1});
      if (d<best) best=d,a=v,b=u;
    }
    const float w=len(b-a);
    if (w<20) return;
    const vec2 r=norm(b-a);
    MB m=facade({a.x,CURB+h.H,a.y},{r.x,0,r.y},{-r.y,0,r.x});
    for (float z : {-.54f,-1.67f}) {
      for (float f : {.25f,.75f}) {
        const float c=w*f, hw=w*.25f-.9f;
        m.st=S(0x98816e,M_WOOD,.8f);
        m.box({c,.32f,z},{hw,.054f,.231f});
        m.st=S(0xc7c7be,M_METAL,.62f);
        m.box({c,.39f,z},{hw,.022f,.21f});
        if (fine) for (int i=-3;i<=3;i++)
          m.box({c+i*hw*.302f,.14f,z},{.046f,.14f,.19f});
      }
    }
    if (h.H>1.1f) return;
    m.st=S(0x676967,M_METAL,.55f);
    for (int j=0;j<=10;j++) m.box({w*j*.1f,.496f,-.05f},{.043f,.496f,.043f});
    m.box({w*.5f,.986f,-.05f},{w*.5f,.043f,.043f});
    m.st=S(0x6b706b,M_FENCE);
    m.quadUV({0,0,-.05f},{w,0,-.05f},{w,.98f,-.05f},{0,.98f,-.05f},{0,0,w,.98f});
    if (fine) hold(m,{0,0,-.09f},{w,1.03f,-.01f},SF_METAL);
  }
  bool townKnown(const TownHouse &h, bool fine) {  // false: it looks like others of its kind
    const TownLook &k = gTown.looks[h.look];
    const std::string t = k.get("type");
    if (k.has("ballstand") && h.H<3 && h.y0==0) labattStand(fine);
    if (k.has("bleacher")) ballBenches(h,fine);
    if (const auto *d = airDome(h)) return townDome(h, *d, fine), true;
    if (k.has("villagewing")) {
      const TownFront t = townFront(h,k);
      const Finish pale = S(0xe9e5d9,M_PLAIN,.8f);
      sides(t.X,{-t.a,0,-t.b},{t.a,h.H,t.b},[&](MB m,float w,int face) {
        m.st = pale;
        flatWall(m,0,w,0,h.H);
        villageBoards(m,w,h.H,face>1 ? 1.57f : 0,fine);
        if (face==0) {
          m.st=S(0x42483e,M_WOOD,.73f);
          flatWall(m,w*.51f,w*.82f,.21f,2.56f,.09f);
          m.st=S(0x23372c,M_WOOD,.74f);
          flatWall(m,w*.53f,w*.8f,.23f,2.47f,.12f);
        }
      });
      ridge(t.X*mYaw(PI/2),-t.b,t.b,0,t.a,h.H,1.57f,S(0x87949c,M_METAL,.51f),pale,.2f);
      if (fine) townSolid(h,CURB,CURB+h.H);
      return true;
    }
    if (k.has("villagebell") || ((k.has("nelson") || k.has("sava")) && k.has("facade"))) {
      // Drum and canopy volumes. Their skins are continuous with the front.
      if (fine && h.y0 > 0) townSolid(h, CURB + h.y0, CURB + h.H);
      return true;
    }
    if (h.y0 > 0 && k.has("trinity")) return trinityDome(h, fine, k.is("mat", "brick")), true;
    if (isChurch(h)) return townChurch(h, k, fine), true;
    if (otherFaith(h)) return townPrayerHall(h, fine), true;
    if (h.kind == TB_HOUSE && h.old() && !k.has("facade")) return townOldHouse(h, k, fine), true;
    if (t == "arena") return townArena(h, k, fine), true;
    if (t == "market") return townMarket(h, k, fine), true;
    if (t == "station") return townStation(h, k, fine), true;
    if (t == "theatre") return townTheatre(h, k, fine), true;
    if (t == "shell") return townShell(h, k, fine), true;
    // Keep Lilley's free of the facade tag at bake time so city_fronts can
    // split out Dough EV and its neighbours before we draw the remaining row.
    if (k.has("facade") || k.has("lilley") || h.y0 > 0) return townVolume(h, k, fine), true;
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
  // An open park gate. The optional arch carries the park name above the path.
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
    if (!k.has("arch")) return;
    // The ironwork spans the gap between the tall piers. Each letter stands
    // on the middle rail, following the curve and facing the street.
    MB m = on(X, {}, {1, 0, 0});
    m.st = S(0x27292a, M_METAL, .49f);
    const float r = w - .57f;
    auto rail = [&](float x, int i) {
      const float q = x / r;
      return h - .67f + .59f * i + (.74f + .12f * i) * (1 - q * q);
    };
    for (int i = 0; i < 3; i++) {
      const int n = fine ? 32 : 12;
      for (int j = 0; j < n; j++) {
        const float x = r * (2.f * j / n - 1), z = r * (2.f * (j + 1) / n - 1);
        strut(m, {x, rail(x, i), 0}, {z, rail(z, i), 0}, .063f, .09f);
      }
    }
    for (float s : {-1.f, 1.f}) {
      strut(m, {s * r, rail(r, 0), 0}, {s * r, rail(r, 2), 0}, .08f, .1f);
      for (float y : {.88f, 2.01f}) strut(m, {s * w, y, 0}, {s * (w + d), y, 0}, .055f, .055f);
      if (fine) for (float x = w + .68f; x < w + d - .49f; x += .19f)
        m.cyl({s * x, .75f, 0}, {s * x, 2.14f, 0}, .016f, .016f, 5);
    }
    if (!fine) return;
    for (int i = -6; i <= 6; i++) {
      const float x = i * r / 7, y = .5f * (rail(x, 0) + rail(x, 1));
      for (int j = 0; j < 12; j++) {
        auto point = [&](float t) { return vec3{x + .206f * cosf(t), y + .32f * sinf(t), 0}; };
        m.cyl(point(j * PI / 6), point((j + 1) * PI / 6), .018f, .018f, 4, false);
      }
    }
    const auto &font = tType[10];
    const std::string name = k.get("arch");
    const float scale = 1.88f * r / std::max(.1f, typeW(font, name, 1));
    float x = -.94f * r;
    for (char c : name) {
      const std::string letter(1, c);
      const float dx = .5f * typeW(font, letter, scale);
      x += dx;
      if (c != ' ') {
        MB q = m;
        q.X = m.X * mTrans({x, rail(x, 1), .04f}) * mQuat(qaxis({0, 0, 1}, atanf(-1.72f * x / (r * r))));
        typeSet(q, font, letter, 0, -inkOf(font, letter).x * scale, 0, scale, 0x18191a, 0);
      }
      x += dx;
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
  // Molly Bloom's at the railway. The two signs meet at a cut corner
  // with a red turret over a dark stone pier.
  void bloomsEntry(const mat4 &X, bool fine) {
    MB m = on(X, {}, {1, 0, 0});
    const Finish slate = S(0x424042, M_STONE, .89f), black = S(0x201e20, M_METAL, .45f),
                 red = S(0x761d28, M_PLAIN, .62f);
    m.st = slate;
    for (float x : {-2.63f, 2.73f}) {
      const vec3 a{x - .43f, -.51f, -.47f}, b{x + .43f, 2.67f, .89f};
      m.bbox(a, b);
      if (fine) hold(m, a, b, SF_CONCRETE, false);
    }
    m.st = black;
    m.bbox({-2.28f, -.44f, -.42f}, {2.39f, 2.71f, .689f});
    if (fine) hold(m, {-2.28f, -.44f, -.42f}, {2.39f, 2.71f, .689f}, SF_CONCRETE);
    for (int i = 0; i < 4; i++) {
      const float x = -1.59f + 1.06f * i;
      // The projecting stone base behind the doors reaches past the wall.
      const float u = 62 * 25.2f + 10 + x;
      m.st = S(0xffffff, M_SHOPWIN, .1f);
      m.quadUV({x - .495f, .15f, .712f}, {x + .495f, .15f, .712f},
               {x + .495f, 2.51f, .712f}, {x - .495f, 2.51f, .712f},
               {u - .495f, 0, u + .495f, 2.36f});
      m.st = red;
      for (float y : {.11f, .88f, 2.12f, 2.55f}) m.box({x, y, .738f}, {.54f, .052f, .051f});
      for (float d : {-.51f, .51f}) m.box({x + d, 1.33f, .741f}, {.046f, 1.33f, .054f});
    }
    for (float x : {-1.59f, 1.59f}) {
      m.box({x, 1.29f, .736f}, {.022f, 1.18f, .039f});
      for (float y : {.49f, 1.49f}) m.box({x, y, .736f}, {.5f, .025f, .039f});
    }
    m.st = S(0xab8854, M_METAL, .42f);
    for (float x : {-.138f, .138f}) m.box({x, 1.24f, .826f}, {.022f, .245f, .054f});
    m.st = red;
    m.bbox({-3.09f, 2.59f, -.42f}, {2.85f, 4.1f, 1.017f});
    if (fine) hold(m, {-3.09f, 2.59f, -.42f}, {2.85f, 4.1f, 1.017f}, SF_CONCRETE);
    auto drum = [&](float a, float b, float r, Finish st) {
      m.st = st;
      m.cyl({2.87f, a, .352f}, {2.87f, b, .352f}, r, r, 8);
    };
    drum(-.51f, 2.63f, .797f, slate);
    if (fine) hold(m, {2.26f, -.51f, -.26f}, {3.48f, 2.63f, .962f}, SF_CONCRETE);
    if (fine) {
      // Stacked grey stone on the corner and the pier at the other end.
      const unsigned tones[] = {0x575557, 0x484849, 0x525052, 0x484546, 0x606063};
      for (int i = 0; i < 19; ++i) {
        float y = i * .145f - .092f;
        for (int j = 0; j < 5; ++j) {
          float a = (j - 1.5f) * PI * .25f;
          MB q = on(m.X, {2.87f, y, .352f}, {sinf(a), 0, cosf(a)});
          float joint = (i + j) % 2 ? -.094f : .135f;
          q.st = S(tones[(i + 2 * j) % 5], M_STONE, .88f);
          q.bbox({-.305f, -.066f, .726f}, {joint, .066f, .754f});
          q.st = S(tones[(i + 2 * j + 3) % 5], M_STONE, .88f);
          q.bbox({joint + .009f, -.066f, .726f}, {.305f, .066f, .751f});
        }
        float joint = i % 2 ? -2.51f : -2.77f;
        m.st = S(tones[(i * 3) % 5], M_STONE, .88f);
        m.bbox({-3.056f, y - .066f, .887f}, {joint, y + .066f, .914f});
        m.st = S(tones[(i * 3 + 1) % 5], M_STONE, .88f);
        m.bbox({joint + .01f, y - .066f, .887f}, {-2.204f, y + .066f, .911f});
      }
    }
    drum(2.58f, 4.12f, 1.04f, red);
    drum(4.12f, 5.28f, .787f, red);
    for (float y : {2.6f, 4.11f, 5.25f})
      drum(y, y + .071f, y > 5 ? .861f : 1.08f, black);
    if (!fine) return;
    for (int i = 0; i < 5; i++) {
      const float a = (i - 1.5f) * PI * .25f;
      MB face = on(m.X, {2.87f, 0, .352f}, {sinf(a), 0, cosf(a)});
      face.st = black;
      face.box({0, 3.35f, .97f}, {.367f, .486f, .015f});
      face.st = red;
      face.box({0, 3.35f, .99f}, {.321f, .44f, .012f});
      face.st = black;
      face.box({0, 4.72f, .733f}, {.093f, .444f, .014f});
      face.st = red;
      face.box({0, 4.72f, .751f}, {.052f, .398f, .012f});
    }
  }
  void bloomsPatio(const mat4 &X, bool fine) {
    MB m = on(X, {}, {1, 0, 0});
    const Finish red = S(0x761d28, M_PLAIN, .62f);
    m.st = red;
    m.bbox({-3.42f, -.53f, -.83f}, {2.86f, 4.1f, 0});
    if (fine) hold(m, {-3.42f, -.53f, -.83f}, {2.86f, 4.1f, 0}, SF_CONCRETE, false);
    m.st = S(0x282328, M_METAL, .21f);
    flatWall(m, -2.69f, 2.32f, .22f, 2.51f, .018f);
    m.st = red;
    for (int j = 0; j <= 8; j++)
      m.box({-2.69f + j * .626f, 1.34f, .057f}, {.037f, 1.245f, .053f});
    for (float y : {.2f, .72f, 1.28f, 1.92f, 2.52f})
      m.box({-.185f, y, .061f}, {2.55f, .038f, .058f});
    m.st = S(0x424042, M_STONE, .89f);
    m.box({2.616f, 1.04f, .013f}, {.23f, 1.55f, .133f});
  }
  void bloomsSign(const mat4 &X, const TownLook &k, const char *name) {
    const bool side = k.is("blooms", "side");
    MB m = on(X, {side ? .426f : .102f, 3.34f, side ? .112f : .401f}, {1, 0, 0});
    const float w = side ? 2.977f : 2.68f;
    m.st = S(0x80212c, M_PLAIN, .66f);
    m.box({}, {w, .729f, .127f});
    for (float y : {-.657f, .657f})
      m.box({0, y, .153f}, {w + .046f, .061f, .101f});
    m.st = S(0x231f22, M_PLAIN, .63f);
    m.box({0, 0, .14f}, {w - .442f, .464f, .039f});
    m.box({0, .736f, .056f}, {w + .064f, .038f, .235f});
    shopName(m, name, 12, 0, .014f, .201f, 2 * w - 1.43f, .484f, k.ink("ink", 0xecc77d), .082f, false);
  }
  // Salon Thairapy at the Selby Building. Set the glass just beyond the
  // projecting sill. The pavement here is level in the terrain mesh.
  void thairapyEntry(const mat4 &X, const TownLook &k, bool fine) {
    MB m = on(X, {}, {1, 0, 0});
    const float door = 1.04f;
    const vec3 p = xform(m.X, {door, 0, .54f});
    const float y = gTown.lift(p) - k.num("up", 0) + .045f;
    const Finish silver = S(0xbfc1bf, M_METAL, .42f), iron = S(0x23242a, M_METAL, .52f);
    m.st = S(0xb7afa5, M_PLAIN, .82f);
    m.bbox({-2.19f, y - .35f, -.4f}, {2.19f, y + 2.69f, .36f});
    if (fine) hold(m, {-2.19f, y - .35f, -.4f}, {2.19f, y + 2.69f, .36f}, SF_CONCRETE);
    const float u = 12 * 25.2f + 9.9f;
    m.st = S(0xffffff, M_SHOPWIN, .1f);
    m.quadUV({-1.52f,y,.378f},{1.59f,y,.378f},{1.59f,y+2.41f,.378f},{-1.52f,y+2.41f,.378f},
             {u-1.52f,0,u+1.59f,2.41f});
    m.st = silver;
    for (float x : {-1.53f, -.52f, .49f, 1.59f})
      m.box({x, y + 1.22f, .406f}, {x < 0 && x > -1 ? .011f : .033f, 1.22f, .034f});
    for (float a : {.047f, 2.39f}) m.box({.03f, y + a, .403f}, {1.59f, .049f, .041f});
    if (fine) {
      m.box({door, y + .115f, .418f}, {.528f, .062f, .032f});
      m.box({1.5f, y + 1.01f, .494f}, {.014f, .24f, .018f});
      for (float h : {.8f, 1.22f}) m.box({1.5f, y + h, .47f}, {.014f, .014f, .057f});
      m.st = iron;
      m.box({1.86f, y + 1.31f, .39f}, {.051f, .126f, .039f});
      // Keep the rail clear of the right-hand leaf and the walking line.
      for (float x : {-1.94f, 1.97f}) {
        m.box({x, y + .88f, .97f}, {.034f, .032f, .63f});
        m.box({x, y + .11f, .97f}, {.019f, .019f, .60f});
        for (int i = 0; i <= 8; ++i) {
          float d = i == 8 ? .026f : .012f;
          m.box({x, y + .39f, .4f + .146f * i}, {d, .49f, d});
        }
        hold(m,{x-.03f,y-.1f,.36f},{x+.03f,y+.91f,1.59f},SF_METAL);
      }
    }
    // Quarter-round hood with a flat valance and two closed ends.
    m.st = S(0x16161c, M_PLAIN, .68f);
    const float b = y + 2.38f;
    m.bbox({-2.15f,b,.03f},{2.15f,b+.64f,1.02f});
    const auto curve = [&](float x, int i) {
      float a = i * PI / 16;
      return vec3{x, b + .64f + .67f * sinf(a), .03f + .99f * cosf(a)};
    };
    for (int i = 0; i < 8; ++i) {
      m.quad(curve(-2.15f,i),curve(2.15f,i),curve(2.15f,i+1),curve(-2.15f,i+1));
      for (float x : {-2.15f,2.15f}) {
        const vec3 n{x < 0 ? -1.f : 1.f,0,0};
        const auto v = m.vert({x,b+.64f,.03f},n,{0,0});
        m.vert(curve(x,i),n,{1,0});
        m.vert(curve(x,i+1),n,{1,1});
        m.tri(v,v+1+(x>0),v+1+(x<0));
      }
    }
    m.st = silver;
    m.box({0,b,1.02f},{2.16f,.016f,.019f});
    // The white letters spell hair within the name. Keep one baseline and spacing.
    const Type &t = tType[8];
    const float h = std::min(.62f, 3.74f / std::max(.1f, typeW(t,"salon thairapy",1)));
    float x = -.5f * typeW(t,"salon thairapy",h);
    if (written) signOf = "SALON THAIRAPY", signNo++;
    for (const char *part : {"salon t", "hair", "apy"}) {
      const float w = typeW(t,part,h);
      typeSet(m,t,part,x+.5f*w,b+.335f,1.039f,h,*part=='h' ? 0xfffcf8 : 0xe35861,.08f);
      x += w;
    }
  }
  void townBoard(const mat4 &X, const TownLook &k, bool fine) {
    if (k.has("thairapy")) return thairapyEntry(X, k, fine);
    std::vector<std::string> row;
    for (const char *p = plazaRows(X, k); *p;) {
      const size_t n = strcspn(p, ",");
      row.push_back({p, p + n});
      p += n + (p[n] == ',');
    }
    if (k.has("blooms") && row.size() == 1) return bloomsSign(X, k, row.front().c_str());
    const float h = k.num("h", .5f), w = k.num("w", 4), y = k.num("y", 0), d = k.num("d", .3f), q = h * 1.55f, foot = k.num("foot", 0), H = foot + row.size() * q + h * .3f;
    const bool panel = k.has("bg");
    if (panel) lump(X, {-d * .5f, y, -w * .5f}, {d * .5f, y + H, w * .5f}, S(k.ink("bg", 0), M_PLAIN, .6f), y > 0 ? 0 : 4);
    if (k.has("roadhouse") && row.size() == 3) {
      // One post at the patio rail. Leave the changeable bill blank.
      const float leg = -w * .5f - .093f;
      const vec3 lo{-.089f, -.24f, leg - .089f}, hi{.089f, y + H, leg + .089f};
      lump(X, lo, hi, S(0x28292d, M_METAL, .69f), 0);
      if (fine) {
        lumpSolid(X, lo, hi, SF_METAL);
        lumpSolid(X, {-d * .5f, y, -w * .5f}, {d * .5f, y + H, w * .5f}, SF_METAL);
      }
      for (float s : {-1.f, 1.f}) {
        MB m = on(X, {s * d * .5f, y, 0}, {s, 0, 0});
        m.st = S(0xab9e88, M_METAL, .57f);
        for (float t : {0.f, .38f * H, H}) m.box({0, t, .013f}, {w * .5f, .028f, .033f});
        for (float x : {-.5f * w, .5f * w}) m.box({x, H * .5f, .013f}, {.027f, H * .5f, .033f});
        m.st = S(0xe3dfd4, M_PLAIN, .65f);
        flatWall(m, -.48f * w, .48f * w, .05f, .38f * H - .05f, .016f);
        m.st = S(0x968f82, M_METAL, .6f);
        for (float f : {.13f, .25f}) m.box({0, H * f, .023f}, {w * .48f, .011f, .011f});
        const unsigned white = k.ink("ink", 0xf4f2ea);
        shopName(m, row[0].c_str(), 4, -.351f * w, .914f * H, .041f, .208f * w, .09f * H, white, .18f, false);
        shopName(m, row[1].c_str(), 5, 0, .747f * H, .048f, .815f * w, .217f * H, k.ink("red", 0xca3438), .24f, false);
        shopName(m, row[2].c_str(), 2, 0, .468f * H, .04f, .887f * w, .092f * H, white, .18f, false);
      }
      return;
    }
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
      if (k.has("clippers") && row.size() == 2) {
        const unsigned ink = k.ink("ink", 0x211f23);
        shopName(m, row[0].c_str(), 0, 0, .46f, .018f, w - .28f, .133f, ink, 0, false);
        shopName(m, row[1].c_str(), 0, 0, .216f, .018f, w - .17f, .221f, ink, 0, false);
        continue;
      }
      if (k.has("cedar") && row.size() == 2) {
        m.st = S(0x955b34, M_STONE, .86f);
        m.box({0, foot * .5f - .12f, 0}, {w * .48f, foot * .5f + .12f, .085f});
        m.st = S(0x372c28, M_METAL, .59f);
        for (float x : {-.5f * w, .5f * w})
          m.box({x, (H + foot) * .5f, 0}, {.046f, (H - foot) * .5f, .048f});
        for (float t : {foot, H})
          m.box({0, t, 0}, {w * .5f + .045f, .047f, .051f});
        shopName(m, "THE", 0, -.79f, foot + .86f, .023f, .26f, .1f, 0x38261e, 0);
        shopName(m, row[0].c_str(), 0, 0, foot + .64f, .023f, w - .21f, h, 0x38261e, 0);
        shopName(m, row[1].c_str(), 0, 0, foot + .37f, .023f, w - .22f, .129f, 0x38261e, 0);
        continue;
      }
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
        if (!i && k.has("archrise")) {
          const Type &t = tType[0];
          const float size = std::min(h, (w - h * .5f) / std::max(.1f, typeW(t, row[i], 1)));
          const float width = typeW(t, row[i], size), rise = k.num("archrise", 0);
          float x = -.5f * width;
          if (written) signOf = row[i], signNo++;
          for (char letter : row[i]) {
            const std::string glyph(1, letter);
            const float advance = typeW(t, glyph, size);
            const float u = (2 * x + advance) / std::max(.01f, width);
            if (letter != ' ')
              typeSet(m, t, glyph, x + advance * .5f, at + rise * (.5f - u * u), .05f, size, k.ink("ink", 0x343232), 0);
            x += advance;
          }
          continue;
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
    if (k.has("blooms")) return bloomsPatio(X, fine);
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
    if (k.has("blooms")) return bloomsEntry(X, fine);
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
    bool spans(vec2 p) const {
      const vec2 a = local({p.x, 0, p.y});
      return fabsf(a.x) <= L && a.y >= -z0 && a.y <= z1;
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
        // Paving around the memorial. The first step extends below grade
        // so that a slope across the lawn cannot leave it hanging.
        const float front = w * .7f + 3.65f;
        lump(X, {-w - 2.1f, -.36f, -front}, {w + 2.1f, .035f, front + .45f}, S(0xb9ae9d, M_STONE, .93f, 0, .45f));
        for (int i = 0; i < 3; i++) {
          const float x = w + 1.43f - i * .43f, z = w * .7f + 2.4f - i * .7f;
          const vec3 lo{-x, i ? i * .28f : -.14f, -z}, hi{x, (i + 1) * .28f, z};
          lump(X, lo, hi, P);
          if (fine) lumpSolid(X, lo, hi, SF_CONCRETE);
        }
        // The plinth, the narrowing courses and the projecting lid.
        const auto tier = [&](float lo, float hi, float width, Finish f) {
          const float r = w * width;
          lump(X, {-r, .84f + lo * h, -r * .7f}, {r, .84f + hi * h, r * .7f}, f, 0);  // the projecting cap is visible from below
        };
        const Finish cap = S(0xd1cab9, M_STONE, .86f, 0, .6f);
        tier(0, .07f, 1.12f, P);
        tier(.07f, .17f, 1.07f, P);
        tier(.17f, .186f, 1.085f, cap);
        for (int i = 0; i < 14; i++) {
          const float a = .186f + .047f * i, r = .935f - i * .012f;
          tier(a, a + .047f, r, S(rgb(0xada391) * (.86f + .11f * ((i * 5) % 4)), M_STONE, .9f, 0, .55f));
        }
        tier(.844f, .881f, .74f, P);
        tier(.881f, .91f, .73f, cap);
        tier(.91f, .968f, .68f, P);
        tier(.968f, .981f, .72f, P);
        tier(.981f, .989f, .745f, cap);
        tier(.989f, 1, .45f, P);
        if (fine) {
          MB chain = mb();
          chain.X = X;
          chain.st = S(0x242729, M_METAL, .53f, 0, .47f);
          const float post = 1.58f;
          for (float x : {-post, post}) {
            chain.cyl({x, 0, front}, {x, 1, front}, .075f, .05f, 10);
            for (float y : {.1f, .77f, 1.f}) chain.ball({x, y, front}, {.09f, .078f, .09f}, 8, 5);
            chain.cyl({x, 1, front}, {x, 1.18f, front}, .061f, .006f, 8);
          }
          const auto link = [&](int j) {
            const float u = j / 12.f - 1;
            return vec3{post * u, .42f + .36f * u * u, front};
          };
          for (int j = 0; j < 24; j++) chain.cyl(link(j), link(j + 1), .018f, .018f, 5, false);
          lumpSolid(X, {-post - .07f, 0, front - .07f}, {post + .07f, .78f, front + .07f}, SF_METAL);
          for (float e : {-1.f, 1.f}) {
            MB m = on(X, {0, 0, e * w * .7f}, {0, 0, e});
            // The front faces Dufferin. Each line sits on its own course.
            const auto inscription = [&](int j, const char *text) {
              const float y = .84f + h * (.186f + .047f * (j + .61f)), z = w * .7f * (.935f - j * .012f - 1);
              // Keep the Korean War dates inside the middle block. The line below
              // runs above the bed joint and behind the three flagstaffs.
              const float width = j == 8 ? 1.52f : w * 1.55f;
              shopName(m, text, 3, 0, y + (j == 7 ? .082f : 0.f), z + .018f, width, .185f, 0x514737, 0, false);
            };
            inscription(11, "M C M");
            inscription(10, e > 0 ? "X X X I X" : "X L V");
            if (e > 0) {
              inscription(8, "KOREA  1950  1953");
              inscription(7, "AFGHANISTAN   2001   2014");
              const float y = .84f + .121f * h, z = .07f * w * .7f;
              m.st = S(0xa98e5a, M_METAL, .48f, 0, .56f);
              m.box({0, y, z + .027f}, {.75f, .29f, .033f});
              m.st = S(0x402c20, M_METAL, .56f, 0, .25f);
              flatWall(m, -.727f, .727f, y - .27f, y + .27f, z + .064f);
              shopName(m, "IN HONOUR OF THOSE WHO DIED", 0, 0, y + .16f, z + .072f, 1.34f, .083f, 0xc5a675, 0, false);
              shopName(m, "IN WAR AND CONFLICT", 0, 0, y + .058f, z + .072f, 1.2f, .083f, 0xc5a675, 0, false);
            }
            m.st = S(0x302f28, M_METAL, .48f, 0, .42f);
            for (float x : {-.76f, 0.f, .76f}) {
              const float low = .84f + h * .186f, high = low + h * .364f;
              m.cyl({x, low, .073f}, {x, high, .073f}, .039f, .035f, 8);
              for (float y : {low + .08f, low + .25f, high - .08f, high})
                m.ball({x, y, .073f}, {.091f, .087f, .091f}, 8, 5);
              for (float y : {low + .47f, high - .92f})
                m.cyl({x, y, -.4f}, {x, y, .073f}, .035f, .035f, 6);
            }
          }
          lumpSolid(X, {-w * 1.12f, 0, -w * .8f}, {w * 1.12f, h, w * .8f}, SF_CONCRETE);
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
            m.bbox({x(i), -.38f, z - .2f}, {x(i + 1), .15f, z + .2f});
            for (float r : {.55f, 1.0f}) m.bbox({x(i), r, z - .06f}, {x(i + 1), r + .12f, z + .06f});
          }
          for (int i = 0; fine && i < n; i++) w.solid(*this, x(i), x(i + 1), z - .2f, z + .2f, -.38f, 1.15f, SF_METAL);
        }
        // Floor beams at the hangers, with stringers and diagonal ties visible from the river.
        m.st = F;
        for (int i = 0; i < n; i++) {
          const float a = x(i), b = x(i + 1);
          m.bbox({a - .075f, -.51f, -z0 - .18f}, {a + .075f, -.27f, w.z0 + .04f}, 0);
          m.bbox({a - .13f, -.55f, -z0 - .18f}, {a + .13f, -.51f, w.z0 + .04f}, 0);
          if (!fine) continue;
          for (int j = -2; j <= 2; j++) {
            const float z = j * z0 * .32f;
            m.bbox({a, -.42f, z - .055f}, {b, -.245f, z + .055f}, 0);
          }
          for (float z : {-z0, z0}) bar({a, -.525f, z}, {b, -.525f, -z}, .034f);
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
            if (i == n) break;
            const auto rail = [&](float l, float r) {
              if (r <= l) return;
              const int count = std::max(1, (int)ceilf((r - l) / .29f));
              if (fine) for (int j = 1; j < count; j++) {
                const float p = lerp(l, r, (float)j / count);
                m.bbox({p - .012f, .02f, b - .045f}, {p + .012f, 1.1f, b - .02f}, 0);
              }
              for (float p : {l, r}) m.bbox({p - .035f, .02f, b - .07f}, {p + .035f, 1.12f, b});
              for (float y : {.13f, 1.1f}) m.bbox({l, y, b - .06f}, {r, y + .04f, b - .01f});
              if (fine) w.solid(*this, l, r, b - .08f, b, -.45f, 1.14f, SF_METAL);
            };
            const float stair = k.num("stairx", -w.E);
            rail(x(i), std::min(x(i + 1), stair - TownFlight::half));
            rail(std::max(x(i), stair + TownFlight::half), x(i + 1));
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
      if (s == "vehicle" && k.is("kind", "tank") && rollerSite(q.p.x, q.p.y)) {
        townRoller(X, q, fine);
        continue;
      }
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
