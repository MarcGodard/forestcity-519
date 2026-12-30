  // ---- what age and use put on the walls of a shopping street: openings with depth, stains, gear, backs ----
  // A corner of a wall of brick or stone can be dirty: the fourth part of its colour, 1 clean, 0 black with water, read as `drip` in renderer.h. Only for those two, their shader has a roughness of its own.
  static void stained(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, float foot, float head) {
    if (m.st.mat != M_BRICK && m.st.mat != M_STONE) return m.quad(a, b, c, d);
    m.quad(a, b, c, d);
    Vtx *const v = &m.out->v[m.out->v.size() - 4];
    for (int i = 0; i < 4; i++) v[i].c[3] = MB::b8(1 - (i < 2 ? foot : head));
  }
  static void stainedWall(MB &m, float x0, float x1, float y0, float y1, float z, float foot, float head) {
    if (x1 - x0 > .01f && y1 - y0 > .01f) stained(m, {x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}, foot, head);
  }
  // A flat wall, darker for the last metre under its edge.
  static void agedWall(MB &m, float x0, float x1, float y0, float y1, float z, float soot) {
    const float e = std::min(1.3f, (y1 - y0) * .5f);
    stainedWall(m, x0, x1, y0, y1 - e, z, 0, 0), stainedWall(m, x0, x1, y1 - e, y1, z, 0, soot);
  }
  static float reveal(const std::string &kind) { return kind == "wide" ? .1f : .17f; }
  // That wall with holes for its windows, given row by row from below, and what rain leaves under each sill. rev: how deep they are.
  static void piercedWall(MB &m, float x0, float x1, float y0, float y1, float z, const std::vector<Pane_> &win, float rev, float soot) {
    const Finish wall = m.st;
    Finish in = wall;
    in.col = in.col * .82f;
    float y = y0;
    for (size_t i = 0; i < win.size();) {
      size_t j = i;
      while (j < win.size() && win[j].row == win[i].row) j++;
      const float ya = win[i].y, yb = ya + win[i].h, d = std::min(1.25f, ya - y);
      stainedWall(m, x0, x1, y, ya - d, z, 0, 0);
      float x = x0, s = x0;
      for (size_t k = i; k < j; k++) {
        const Pane_ &q = win[k];
        const float a = q.x - q.w * .5f, b = q.x + q.w * .5f, l = k > i ? win[k - 1].x + win[k - 1].w * .5f : x0, r = k + 1 < j ? win[k + 1].x - win[k + 1].w * .5f : x1;
        const float pa = a - std::min(.12f, (a - l) * .4f), pb = b + std::min(.12f, (r - b) * .4f);
        stainedWall(m, s, pa, ya - d, ya, z, 0, 0);
        stainedWall(m, pa, pb, ya - d, ya, z, 0, .22f + .5f * fract1(q.x * 7.31f + q.y * 3.7f));
        s = pb;
        stainedWall(m, x, a, ya, yb, z, 0, 0);
        x = b;
        const float up = yb - (q.arch ? q.w * .5f : 0);
        if (q.arch)
          for (int n = 0, N = 8; n < N; n++) {
            const auto at = [&](int t) { const float e = PI * t / N; return vec2{q.x - q.w * .5f * cosf(e), up + q.w * .5f * sinf(e)}; };
            const vec2 p = at(n), e = at(n + 1);
            stained(m, {p.x, p.y, z}, {e.x, e.y, z}, {e.x, yb, z}, {p.x, yb, z}, 0, 0);
            m.st = in;
            m.quad({p.x, p.y, -rev}, {e.x, e.y, -rev}, {e.x, e.y, z}, {p.x, p.y, z});
            m.st = wall;
          }
        m.st = in;
        m.quad({a, ya, z}, {a, ya, -rev}, {a, up, -rev}, {a, up, z}), m.quad({b, ya, -rev}, {b, ya, z}, {b, up, z}, {b, up, -rev});
        if (!q.arch) m.quad({a, yb, -rev}, {b, yb, -rev}, {b, yb, z}, {a, yb, z});
        m.st = wall;
      }
      stainedWall(m, s, x1, ya - d, ya, z, 0, 0), stainedWall(m, x, x1, ya, yb, z, 0, 0);
      y = yb, i = j;
    }
    agedWall(m, x0, x1, y, y1, z, soot);
  }
  static float fract1(float v) { return v - floorf(v); }
  // Sash and glass at the back of such a hole. ajar: how far the lower sash is up.
  void sashWindow(MB &m, const Pane_ &q, unsigned frame, float rev, int cell, int bars, float ajar) {
    const float a = q.x - q.w * .5f, b = q.x + q.w * .5f, y1 = q.y + q.h, up = y1 - (q.arch ? q.w * .5f : 0), z = -rev, u = cell * 3.1f + (3.1f - q.w) * .5f, v = 3.3f * (cell % 7) + .55f;
    m.st = S(0xffffff, M_WINDOW, .1f);
    m.quadUV({a, q.y, z + .02f}, {b, q.y, z + .02f}, {b, y1, z + .02f}, {a, y1, z + .02f}, {u, v, u + q.w, v + q.h});
    m.st = S(frame, M_PLAIN, .6f);
    const float t = .055f, mid = q.y + (up - q.y) * (q.arch ? .62f : .5f);
    for (float x : {a, b - t}) m.bbox({x, q.y, z}, {x + t, up, z + .08f}, 28);
    m.bbox({a, q.y, z}, {b, q.y + t, z + .08f}, 19);
    if (q.arch) {
      for (int i = 0; i < 6; i++) {
        const float e = PI * i / 6, f = PI * (i + 1) / 6, R = q.w * .5f, r = R - t;
        const vec3 o{q.x, up, z + .07f};
        m.quad(o + vec3{-R * cosf(e), R * sinf(e), 0}, o + vec3{-r * cosf(e), r * sinf(e), 0}, o + vec3{-r * cosf(f), r * sinf(f), 0}, o + vec3{-R * cosf(f), R * sinf(f), 0});
      }
    } else
      m.bbox({a, y1 - t, z}, {b, y1, z + .08f}, 19);
    if (bars == 3) {  // of steel, many panes
      const int nx = std::max(2, (int)roundf(q.w / .45f)), ny = std::max(2, (int)roundf(q.h / .5f));
      for (int i = 1; i < nx; i++) m.bbox({lerp(a, b, (float)i / nx) - .013f, q.y, z}, {lerp(a, b, (float)i / nx) + .013f, up, z + .05f}, 28);
      for (int i = 1; i < ny; i++) m.bbox({a, lerp(q.y, up, (float)i / ny) - .013f, z}, {b, lerp(q.y, up, (float)i / ny) + .013f, z + .05f}, 19);
      return;
    }
    if (bars == 4) {  // one large light, or two beside each other
      if (q.w > 1.5f)
        for (int i = 1, n = std::max(2, (int)roundf(q.w / 1.25f)); i < n; i++) m.bbox({lerp(a, b, (float)i / n) - .03f, q.y, z}, {lerp(a, b, (float)i / n) + .03f, up, z + .07f}, 28);
      return;
    }
    m.bbox({a, mid - .03f, z}, {b, mid + .035f, z + .075f}, 19);
    if (bars == 1) m.bbox({q.x - .014f, mid, z}, {q.x + .014f, up, z + .05f}, 28);
    if (bars == 2) m.bbox({q.x - .014f, q.y, z}, {q.x + .014f, up, z + .05f}, 28);
    if (ajar > 0) {
      m.st = S(0x0c0d0f, M_PLAIN, .9f);
      flatWall(m, a + t, b - t, q.y + t, q.y + t + ajar, z + .03f);
      m.st = S(frame, M_PLAIN, .6f);
      m.bbox({a, q.y + ajar, z}, {b, q.y + ajar + .06f, z + .085f}, 19);
    }
  }
  // A plain neighbour in a row of fronts, which nobody has described: a house of its own all the same, in the keys of kit_fronts.inc. Same number, same house, near and far.
  TownLook plainFront(int seed, float w, int floors, float F) {
    Rng r(seed * 7919 + 101);
    TownLook k;
    const auto put = [&](const char *key, const std::string &v) { k.kv.push_back({key, v}); };
    const auto num = [&](const char *key, float v) { char b[24]; snprintf(b, sizeof b, "%.3f", v), put(key, b); };
    const auto ink = [&](const char *key, unsigned c) { char b[12]; snprintf(b, sizeof b, "%06x", c & 0xffffff), put(key, b); };
    const auto one = [&](std::initializer_list<const char *> l) { return std::string(*(l.begin() + r.i((int)l.size()))); };
    const auto of = [&](std::initializer_list<unsigned> l) { return *(l.begin() + r.i((int)l.size())); };
    const unsigned brick = gTown.shade("pal_row", r.i(97), {0xb2a074, 0x8a4a3c, 0xa49268, 0x7a4236, 0x988862, 0x6c4038});
    const int t = r.i(100), n = std::max(1, std::min((int)roundf(w / r.r(2.1f, 3.f)), w > 14 ? 12 : 7));
    const std::string N = std::to_string(n), pair = n >= 4 && n % 2 == 0 ? "2-" + std::string(n == 4 ? "2" : "2-2") : N;
    std::string kind = "flat", rows;
    const unsigned sash = of({0xdcd8cc, 0xdcd8cc, 0xc8c4b8, 0x2a2826, 0x3a2a24, 0x4a4c4e, 0x26342e});
    if (t < 34) {  // of the 1870s and 80s: bows or hoods over the windows, a rich cornice
      kind = one({"seg", "seg", "arch", "flat"});
      ink("wall", brick), ink("trim", of({0xb8ac90, 0xa89c84, 0xc8bea6, 0x8a8474, 0x6a6458}));
      put("cap", one({"hood", "brow", "brow", "key", "key"}));
      put("corn", "bracket"), put("lat", one({"corbel", "tooth", "", "corbel"}));
      num("ww", r.r(.85f, 1.05f)), num("wh", r.r(.56f, .68f));
      if (r.chance(.25f)) ink("quoin", of({0xa89c84, 0x8a8474, 0xb8ac90}));
      if (r.chance(.4f)) ink("band", 0xa89c84);
    } else if (t < 56) {  // about 1900 to 1925: plain stone, brickwork under a small cornice
      ink("wall", brick), ink("trim", of({0xb0a898, 0xc4bca8, 0x9a9284}));
      put("corn", one({"flat", "none", "step", "flat"})), put("lat", one({"tooth", "corbel", "", "diamond"}));
      num("ww", r.r(1.05f, 1.35f)), num("wh", r.r(.5f, .6f));
      if (r.chance(.3f)) ink("pil", hex(rgb(brick) * .96f));
    } else if (t < 73) {  // painted over
      kind = one({"seg", "flat", "flat"});
      const unsigned c = of({0xd6d0c0, 0xc8c4b8, 0xa8a49a, 0x6e6e6c, 0x4a4c4e, 0x7e8a86, 0xb8a888, 0x6a4a44, 0x8c9296, 0x3a3d40});
      put("mat", "painted"), ink("wall", c), ink("trim", r.chance(.5f) ? hex(rgb(c) * .72f) : of({0xdcd8cc, 0x3a3a3a}));
      put("corn", one({"bracket", "flat", "none", "flat"}));
      if (r.chance(.4f)) put("cap", one({"key", "brow"}));
      num("ww", r.r(.9f, 1.2f)), num("wh", r.r(.52f, .64f));
    } else if (t < 86) {  // a new face of the 1960s and 70s
      kind = "wide";
      put("mat", one({"stone", "ribbed", "plain", "plain"})), ink("wall", of({0xb4b0a4, 0x8c8a84, 0x9a9688, 0x6c6a66, 0xa89c88})), ink("trim", 0x8a8c8c);
      put("corn", "none"), num("wh", r.r(.42f, .62f)), num("in", r.r(0, w * .1f));
      if (r.chance(.4f)) ink("panel", of({0x5a5c5c, 0x7a6a58, 0x4c5a60}));
    } else {  // plastered
      put("mat", "plain"), ink("wall", of({0xc4bca8, 0xb4ac9c, 0x9c988c, 0xd0ccc0, 0x7c7870, 0xb09a78})), ink("trim", 0xb0a898);
      put("corn", one({"none", "flat", "none"})), num("ww", r.r(1.f, 1.5f)), num("wh", r.r(.45f, .58f));
    }
    const int f = std::max(1, floors);
    for (int i = 0; i < f; i++) rows += (i ? "," : "") + (i + 1 == f && f > 1 && t < 34 && r.chance(.3f) ? std::string("arch") : kind) + ":" + (kind == "wide" ? std::to_string(std::max(1, (n + 1) / 2)) : pair);
    put("rows", rows);
    ink("frame", t >= 73 ? of({0x8a8c8c, 0x4a4844, 0x9c9e9e}) : sash);
    ink("cor", t < 73 ? gTown.shade("pal_trim", r.i(97), {0xc8bea6, 0x3c3632, 0x2f4a40, 0x9a9284, 0x5c2a26}) : of({0x4a4c4e, 0x6e6e6c, 0x8c8a84}));
    num("up", r.r(.45f, 1.5f)), num("head", std::min(F * .12f, .5f));
    if (t < 34 && w > 6 && r.chance(.12f)) k.kv.push_back({"wawn", one({"2a4a34", "5a2420", "26304a"})});
    if (t >= 34 && t < 73 && r.chance(.1f)) ink("shut", of({0x4a3a30, 0x2a3a34, 0x8a8c88}));
    return k;
  }
  // ---- gear ----
  static void cable(MB &m, vec3 a, vec3 b, float sag, float r, int n = 4) {
    const auto at = [&](int i) { const float t = (float)i / n; vec3 p = lerp(a, b, t); p.y -= sag * 4 * t * (1 - t); return p; };
    for (int i = 0; i < n; i++) m.cyl(at(i), at(i + 1), r, r, 4, false);
  }
  static void louvre(MB &m, float x, float y, float w, float h, unsigned c) {  // a grille in the wall
    m.st = S(c, M_METAL, .6f, 0, .2f);
    m.bbox({x, y, 0}, {x + w, y + h, .05f}, 16);
    m.st = S(rgb(c) * .35f, M_PLAIN, .9f);
    flatWall(m, x + .04f, x + w - .04f, y + .04f, y + h - .04f, .054f);
    m.st = S(c, M_METAL, .6f, 0, .2f);
    for (float q = y + .08f; q < y + h - .05f; q += .08f) m.quad({x + .04f, q, .085f}, {x + w - .04f, q, .085f}, {x + w - .04f, q + .05f, .056f}, {x + .04f, q + .05f, .056f});
  }
  static void drainpipe(MB &m, float x, float y0, float y1, float z, unsigned c) {  // with the box it begins in
    m.st = S(c, M_METAL, .6f, 0, .15f);
    m.cyl({x, y0 + .12f, z}, {x, y1, z}, .048f, .048f, 7, false);
    m.cyl({x, y0 + .12f, z}, {x, y0, z + .14f}, .05f, .055f, 7, false);
    for (float y = y0 + 1; y < y1 - .5f; y += 2.3f) m.bbox({x - .075f, y, 0}, {x + .075f, y + .035f, z + .06f}, 16);
    m.bbox({x - .14f, y1 - .05f, 0}, {x + .14f, y1 + .22f, z + .12f}, 16);
  }
  static void gasMeter(MB &m, float x) {  // the grey box on yellow pipe
    m.st = S(0xb8a440, M_METAL, .55f);
    m.cyl({x - .2f, 0, .16f}, {x - .2f, .95f, .16f}, .025f, .025f, 6, false), m.cyl({x - .2f, .95f, .16f}, {x + .2f, .95f, .16f}, .025f, .025f, 6, false);
    m.cyl({x + .2f, .95f, .16f}, {x + .2f, .5f, .16f}, .025f, .025f, 6, false), m.cyl({x + .2f, .95f, .16f}, {x + .2f, 1.3f, .02f}, .025f, .025f, 6, false);
    m.st = S(0x9a9e9e, M_METAL, .6f, 0, .2f);
    m.bbox({x - .16f, .46f, .03f}, {x + .16f, .82f, .26f}, 0);
    m.st = S(0xd8dad8, M_PLAIN, .4f);
    flatWall(m, x - .08f, x + .08f, .64f, .75f, .264f);
  }
  // What hangs on the wall over the shops. top: of the wall; win: what must stay free
  void frontGear(MB &m, float w, float G, float total, float top, const std::vector<Pane_> &win, uint32_t seed, bool old) {
    Rng r(seed * 31 + 17);
    const auto open = [&](float x0, float x1, float y0, float y1) {
      for (auto &q : win)
        if (x1 > q.x - q.w * .5f - .16f && x0 < q.x + q.w * .5f + .16f && y1 > q.y - .2f && y0 < q.y + q.h + .3f) return false;
      return x0 > .05f && x1 < w - .05f;
    };
    if (r.chance(old ? .34f : .15f)) {  // over the board, the pipe goes on inside it
      const float x = r.chance(.5f) ? .13f : w - .13f;
      drainpipe(m, x, G + .28f, top - .55f, .1f, r.chance(.5f) ? 0x4a4642 : 0x8c8a82);
    }
    if (r.chance(.55f)) {  // telephone and power along the street, from house to house
      const float y = G + r.r(.24f, .42f);
      m.st = S(0x1a1a1b, M_PLAIN, .8f);
      for (int i = 0, n = 1 + r.i(3); i < n; i++) cable(m, {.01f, y + i * .035f, .06f}, {w - .01f, y + i * .03f, .06f}, r.r(.02f, .07f), .011f);
      const float x = r.r(.15f, .85f) * w, b = r.r(.1f, .17f);
      m.st = S(r.chance(.5f) ? 0x8e9190 : 0x5c5e5e, M_METAL, .6f, 0, .2f);
      if (open(x - b, x + b, y - .1f, y + .32f)) m.bbox({x - b, y - .1f, 0}, {x + b, y + .3f, .11f}, 16);
      if (r.chance(.6f)) {  // up to where the line of the street comes in
        const float X = r.chance(.5f) ? .32f : w - .32f;
        m.st = S(0x6a6c6c, M_METAL, .6f, 0, .2f);
        if (open(X - .05f, X + .05f, y, total)) {
          m.cyl({X, y, .05f}, {X, total - .7f, .05f}, .02f, .02f, 5, false);
          m.cyl({X, total - .7f, .05f}, {X, total - .6f, .2f}, .03f, .04f, 5, false);
        }
      }
    }
    if (old && r.chance(.3f))  // ends of the rods that hold the wall to its floors
      for (size_t i = 0; i < win.size(); i++)
        if (win[i].i && win[i].row == win[i - 1].row) {
          const float x = (win[i].x + win[i - 1].x) * .5f, y = win[i].y - .32f;
          m.st = S(0x2a2624, M_METAL, .8f);
          for (int s = 0; s < 2; s++) lozenge(m, x, y, s ? .045f : .17f, s ? .17f : .045f, .035f);
        }
    if (r.chance(.16f)) {
      const float x = r.r(.1f, .8f) * w, y = G + .62f;
      if (open(x, x + .5f, y, y + .4f)) louvre(m, x, y, .5f, .36f, 0xa0a29e);
    }
    if (r.chance(.10f)) {  // the arm of a sign that is gone
      const float x = r.r(.1f, .9f) * w, y = G + .7f;
      if (open(x - .1f, x + .1f, y, y + .8f)) {
        m.st = S(0x2a2523, M_METAL, .8f);
        m.cyl({x, y, 0}, {x, y, .95f}, .018f, .018f, 5, false), m.cyl({x, y + .6f, 0}, {x, y, .85f}, .008f, .008f, 4, false);
      }
    }
    if (r.chance(.10f)) {
      const float x = r.r(.15f, .85f) * w;
      dish(m, {x, top + .05f, -.14f}, .3f, r.r(-.6f, .6f));
    }
  }
  // An air conditioner, a box of plywood, a sash that is up: few windows, each by its number.
  void windowGear(MB &m, const Pane_ &q, float rev, uint32_t no) {
    if (q.arch || q.w > 1.6f || q.w < .7f) return;
    if (no % 100 < 7) acUnit(m, q.x, q.y + .02f, -rev + .03f);
  }
  // ---- papers, prints and small things on and beside a door ----
  static void sheet(MB &m, float x, float y, float w, float h, float z, uint32_t no) {
    static const unsigned back[] = {0xecebe4, 0xecebe4, 0xe6e2d2, 0xd8c860, 0xc85040, 0x3a6a9a, 0x2a2a2c};
    const int k = (int)(no % 7);
    m.st = S(back[k], M_PLAIN, .8f);
    flatWall(m, x, x + w, y, y + h, z);
    m.st = S(k > 3 ? 0xe8e6de : 0x4a4a4c, M_PLAIN, .8f);
    if (no & 8) flatWall(m, x + w * .12f, x + w * .88f, y + h * .74f, y + h * .88f, z + .002f);
    for (int i = 0, n = 3 + (int)(no >> 4 & 3); i < n; i++) flatWall(m, x + w * .14f, x + w * (.55f + .3f * fract1(no * .37f + i * .61f)), y + h * (.62f - i * .11f), y + h * (.66f - i * .11f), z + .002f);
  }
  void doorPapers(MB &m, float a, float b, float head, float z, uint32_t seed, bool blank) {
    Rng r(seed * 13 + 5);
    if (b - a < .5f) return;
    m.st = S(0x8c8e8c, M_METAL, .4f, 0, .6f);
    const float x = a + .13f;
    if (!blank) {  // hours, and small round and square prints of what cards they take
      sheet(m, x, 1.5f, .2f, .27f, z, r.i(3));
      for (int i = 0, n = r.i(4); i < n; i++) {
        m.st = S((unsigned)pick_(r, {0x24407c, 0xc83c2c, 0xe0dcd0, 0x3a7a4a, 0xd8a030}), M_PLAIN, .6f);
        flatWall(m, x + i * .075f, x + i * .075f + .062f, 1.38f, 1.425f, z);
      }
    }
    for (int i = 0, n = r.i(blank ? 3 : 4); i < n; i++) {
      const float w = r.r(.14f, .23f), h = w * r.r(1.2f, 1.45f), X = r.r(a + .1f, std::max(a + .11f, b - .1f - w)), y = r.r(1.02f, 1.3f) + (i & 1) * .52f;
      if (y + h < head - .1f && (blank || X > x + .22f || y + h < 1.36f)) sheet(m, X, y, w, h, z + .001f * (i + 1), (uint32_t)r.i(4096));
    }
  }
  static unsigned pick_(Rng &r, std::initializer_list<unsigned> l) { return *(l.begin() + r.i((int)l.size())); }
  // Beside the way in, on the wall: bells and letter box, a camera, a lamp, taps, a meter
  void doorGear(MB &m, float x, float side, float H, uint32_t seed, float room) {  // x: edge of the opening, side: which way the wall goes on, room: how far
    Rng r(seed * 29 + 11);
    if (room < .22f) return;
    const float c = x + side * std::min(.2f, room * .5f);
    if (r.chance(.5f)) {
      m.st = S(0xa8aaa8, M_METAL, .4f, 0, .6f);
      m.bbox({c - .06f, 1.28f, 0}, {c + .06f, 1.5f, .03f}, 16);
      m.st = S(0x1c1c1e, M_PLAIN, .6f);
      for (int i = 0; i < 3; i++) m.bbox({c - .02f, 1.31f + i * .06f, .03f}, {c + .02f, 1.33f + i * .06f, .035f}, 16);
    }
    if (r.chance(.4f)) m.st = S(pick_(r, {0x1c1c1e, 0x6a6c6c, 0x5a2a24}), M_METAL, .5f, 0, .2f), m.bbox({c - .1f, .92f, 0}, {c + .1f, 1.18f, .1f}, 16);
    if (r.chance(.3f)) {
      m.st = S(0xdcdcd8, M_PLAIN, .4f);
      m.bbox({c - .04f, H - .22f, 0}, {c + .04f, H - .14f, .09f}, 16);
      m.st = S(0x0c0c0e, M_PLAIN, .15f);
      m.ball({c, H - .23f, .09f}, {.05f, .05f, .05f}, 8, 5);
    }
  }
  // ---- the back of a house in a row, and walls that saw a neighbour go ----
  bool freeWall(vec2 a, vec2 b) const {  // nobody has built against it
    const vec2 d = norm(b - a), o{-d.y, d.x};
    for (float t : {.25f, .5f, .75f}) {
      const vec2 q = lerp(a, b, t) + o * 1.2f;
      for (int j = gTown.iz(q.y - 30); j <= gTown.iz(q.y + 30); j++)
        for (int i = gTown.ix(q.x - 30); i <= gTown.ix(q.x + 30); i++)
          for (auto &h : gTown.get(i, j).house) {
            bool in = false;
            for (size_t k = 0, l = h.p.size() - 1; k < h.p.size(); l = k++)
              if ((h.p[k].y > q.y) != (h.p[l].y > q.y) && q.x < (h.p[l].x - h.p[k].x) * (q.y - h.p[k].y) / (h.p[l].y - h.p[k].y) + h.p[k].x) in = !in;
            if (in) return false;
          }
    }
    return true;
  }
  static void backDoor(MB &m, float x, Rng &r) {  // of steel, a lamp over it
    const unsigned c = pick_(r, {0x4a4e50, 0x5a3a30, 0x6e6e68, 0x2e3a3c, 0x8a8478});
    m.st = S(rgb(c) * .7f, M_METAL, .6f, 0, .2f);
    m.bbox({x - .08f, .02f, 0}, {x + 1.08f, 2.2f, .06f}, 16);
    m.st = S(c, M_METAL, .6f, 0, .5f);
    m.bbox({x, .05f, .02f}, {x + 1, 2.12f, .085f}, 16);
    m.st = S(rgb(c) * .6f, M_METAL, .7f, 0, .2f);
    flatWall(m, x + .02f, x + .98f, .07f, .32f, .088f);  // kicked for years
    m.st = S(0xa8aaa8, M_METAL, .4f, 0, .6f);
    m.bbox({x + .84f, .98f, .08f}, {x + .92f, 1.2f, .13f}, 16);
    m.st = S(0x55595a, M_METAL, .6f, 0, .2f);
    m.bbox({x + .36f, 2.42f, 0}, {x + .64f, 2.62f, .16f}, 16);
    m.st = S(0xffdca8, M_GLOW, .5f, .35f);
    m.bbox({x + .39f, 2.4f, .03f}, {x + .61f, 2.44f, .14f}, 16);
  }
  // A bin for the shops' garbage, against the wall. False: a car, a lane or a path needs the place.
  bool skip(MB &m, float x, uint32_t seed) {
    for (float d : {.4f, 1.3f, 2.6f, 4.f})
      for (float q : {.1f, 1.f, 1.9f}) {
        const vec3 p = xform(m.X, {x + q, 0, d});
        const TownClass t = gTown.at(p.x, p.z);
        if (t == TC_ROAD || t == TC_APRON || t == TC_WATER || (d < 3 && (t == TC_WALK || t == TC_PATH || t == TC_GRASS))) return false;
        for (auto &s : gTown.stalls) {
          const vec2 o = vec2{p.x, p.z} - s.p;
          const float a = dot(o, s.u), b = dot(o, s.v);
          if (d < 2 && a > -.5f && a < s.n * TownStalls::W + .5f && b > -.5f && b < TownStalls::D + .5f) return false;
        }
      }
    Rng r(seed);
    const unsigned c = pick_(r, {0x2c4a3a, 0x28405a, 0x5a4a34, 0x4a4c4c});
    const vec3 foot = xform(m.X, {x + 1, 0, .8f});
    const float y0 = gTown.height(foot.x, foot.z) - gTown.plain(foot.x, foot.z) - CURB;
    MB o = m;
    o.X = m.X * mTrans({x, y0, .22f});
    o.st = S(c, M_METAL, .65f, 0, .23f);  // weathered steel
    o.bbox({0, .14f, 0}, {1.9f, 1.12f, 1.15f}, 8);
    o.quad({0, 1.12f, 1.15f}, {1.9f, 1.12f, 1.15f}, {1.9f, 1.42f, 0}, {0, 1.42f, 0});
    for (float q : {0.f, 1.9f}) o.quad({q, 1.12f, 0}, {q, 1.12f, 1.15f}, {q, 1.42f, 0}, {q, 1.42f, 0}), o.quad({q, 1.12f, 1.15f}, {q, 1.12f, 0}, {q, 1.42f, 0}, {q, 1.42f, 0});
    o.bbox({-.05f, 1.04f, -.02f}, {1.95f, 1.12f, 1.2f}, 0);
    for (float q : {-.08f, 1.9f}) o.bbox({q, .55f, .2f}, {q + .08f, .75f, .95f}, 0);  // where the truck takes it
    for (int i = 1; i < 4; i++) o.bbox({i * .475f - .03f, .16f, 1.15f}, {i * .475f + .03f, 1.04f, 1.19f}, 16);
    o.st = S(0x1a1b1c, M_PLAIN, .7f);
    for (float q : {.03f, .97f}) o.quad({q, 1.14f, 1.2f}, {q + .9f, 1.14f, 1.2f}, {q + .9f, 1.45f, 0}, {q, 1.45f, 0});
    for (float q : {.12f, 1.66f}) o.bbox({q, 0, .15f}, {q + .1f, .14f, .3f}, 0), o.bbox({q, 0, .85f}, {q + .1f, .14f, 1.f}, 0);
    hold(o, {0, 0, 0}, {1.9f, 1.4f, 1.15f}, SF_METAL, false);
    return true;
  }
  void rearWall(MB &m, const Lot &l, float w, float total, uint32_t seed, bool fine) {
    Rng r(seed * 131 + 7);
    // Only the paint facing the service lane can chip. Keep .75 for intact coats.
    const Finish wall = r.chance(.22f) ? S(pick_(r, {0xc8c4b8, 0x9c988c, 0x7c7c7a}), M_BRICK, .9f, 0, .79f) : wallOf(l, .92f);
    const float G = std::min(l.G, total), F = l.F, rev = .15f;
    std::vector<Pane_> win, shut_;
    const int n = std::max(1, (int)(w / r.r(2.6f, 3.6f)));
    const float ww = r.r(.8f, 1.1f), wh = std::min(1.75f, F * .52f);
    for (int f = 0; f < l.floors; f++)
      for (int i = 0; i < n; i++) {
        const float x = w * (i + .5f) / n + r.r(-.25f, .25f);
        if (w < 2 || r.chance(.12f)) continue;
        (r.chance(.16f) ? shut_ : win).push_back({f, i, clampf(x, .8f, w - .8f), G + f * F + .85f, ww, wh, false});
      }
    m.st = wall;
    stainedWall(m, 0, w, 0, std::min(.5f, G), 0, .55f, .2f), stainedWall(m, 0, w, std::min(.5f, G), G, 0, .1f, 0);
    if (G >= total - .05f) return;
    if (fine) piercedWall(m, 0, w, G, total, 0, win, rev, r.r(.3f, .8f));
    else flatWall(m, 0, w, G, total);
    const int bars = r.chance(.3f) ? 3 : 0;
    const unsigned frame = pick_(r, {0xc8c4b8, 0x4a4844, 0x3a2a24, 0x8a8c8c});
    for (auto &q : win) {
      const int cell = (int)((seed * 13 + q.row * 31 + q.i) % 600);
      if (fine) {
        sashWindow(m, q, frame, rev, cell, bars, 0);
        m.st = S(0x9a9484, M_STONE, .8f, 0, .5f);
        m.bbox({q.x - ww * .5f - .08f, q.y - .1f, -rev}, {q.x + ww * .5f + .08f, q.y, .06f}, 16);
        windowGear(m, q, rev, seed * 7 + q.row * 13 + q.i * 5);
      } else {
        m.st = S(0xffffff, M_WINDOW, .1f);
        const float u = cell * 3.1f + (3.1f - ww) * .5f, v = 3.3f * (cell % 7) + .55f;
        m.quadUV({q.x - ww * .5f, q.y, .03f}, {q.x + ww * .5f, q.y, .03f}, {q.x + ww * .5f, q.y + wh, .03f}, {q.x - ww * .5f, q.y + wh, .03f}, {u, v, u + ww, v + wh});
      }
    }
    if (!fine) return;
    for (auto &q : shut_) {  // walled up or boarded
      m.st = (q.i + q.row) % 3 ? S(rgb(l.wall) * vec3{.8f, .72f, .7f}, M_BRICK, .9f, 0, .5f) : S(0x9a8462, M_PLY, .8f);
      flatWall(m, q.x - ww * .5f, q.x + ww * .5f, q.y, q.y + wh, .012f);
      m.st = S(0x9a9484, M_STONE, .8f, 0, .5f);
      m.bbox({q.x - ww * .5f - .08f, q.y - .1f, 0}, {q.x + ww * .5f + .08f, q.y, .06f}, 16);
    }
    // the ground floor: a door of steel, meters, a barred window, fans
    for (float x = r.r(.4f, 1.1f); x < w - 2.f; x += r.r(1.5f, 6)) {  // one after the other, as many shops as have their backs here
      backDoor(m, x, r), x += 1.6f;
      if (x + 1.6f < w && r.chance(.5f)) meters(m, x, 1.1f), x += 1.8f;
      if (x + .7f < w && r.chance(.6f)) gasMeter(m, x + .3f), x += .9f;
      if (x + 1.5f < w && r.chance(.6f)) barWindow(m, x + .2f, 1.5f, 1.1f, .8f, (int)((seed + (int)x) % 40)), x += 1.7f;
      if (x + 3.2f < w && r.chance(.3f)) rollGate(m, x + .2f, .02f, 2.6f, 2.7f, tGate, r.chance(.5f) ? r.i(8) : -1), x += 3.2f;
      if (x + 2.4f < w && r.chance(.5f) && skip(m, x + .2f, seed + (int)x)) x += 2.5f;
    }
    if (r.chance(.5f) && w > 3) louvre(m, r.r(.3f, w - 1), 3.f, .6f, .45f, 0x9a9c98);
    if (r.chance(.35f) && w > 4 && G > 3.2f) {  // the duct of a kitchen, up to over the roof
      const float X = r.r(1, w - 1);
      bool clear = true;
      for (auto &q : win) clear &= fabsf(q.x - X) > ww * .5f + .35f;
      if (clear) {
        m.st = S(0xa4a8a8, M_METAL, .5f, 0, .5f);
        m.bbox({X - .22f, 3.f, .06f}, {X + .22f, total + 1.4f, .46f}, 0);
        for (float y = 4; y < total + 1; y += 1.5f) m.bbox({X - .24f, y, .04f}, {X + .24f, y + .04f, .48f}, 0);
      }
    }
    if (l.floors > 1 && w > 7 && r.chance(.3f)) {  // stairs of iron
      const float a = r.r(.02f, .3f);
      char s[40];
      snprintf(s, sizeof s, "stairs=%.3f:%.3f:2a2c2e\n", a, std::min(.97f, a + 6.5f / w));
      frontParts(m, TownLook(s), w, G, total, total, win, true);
    }
    drainpipe(m, r.chance(.5f) ? .2f : w - .2f, .05f, total - .3f, .1f, r.chance(.5f) ? 0x5a5650 : 0x8c8a82);
    if (r.chance(.6f)) {
      m.st = S(0x1a1a1b, M_PLAIN, .8f);
      cable(m, {.05f, G - .2f, .05f}, {w - .05f, G + r.r(-.3f, .3f), .05f}, .08f, .012f);
    }
    if (r.chance(.4f) && w > 4) {
      const float s = r.r(1.2f, 2.2f), X = r.r(.2f, w - s - .2f);
      decal(m, {X, r.r(.5f, 1.2f), .016f}, {s, 0, 0}, {0, s * .417f, 0}, tTags[r.i(8)]);
    }
  }
  void sideWall(MB &m, const Lot &l, float w, float total, int seed, bool fine) {  // of a corner house: upstairs as in front, below bare wall and a few windows
    m.st = wallOf(l);
    const float G = std::min(l.G, total);
    stainedWall(m, 0, w, 0, G, 0, .3f, 0);
    if (total > G + 2) knownFront(m, plainFront(seed, w, l.floors, l.F), w, G, total, seed, fine);
    else flatWall(m, 0, w, G, total);
    Rng r(seed + 77);
    if (G > 3)
      for (float x = r.r(1.2f, 3); x < w - 2.4f; x += r.r(3, 6)) {
        const float h = r.r(1.3f, 1.8f), v = 3.3f * r.i(7) + .55f, u = r.i(400) * 3.1f + .7f;
        m.st = S(0xffffff, M_WINDOW, .1f);
        m.quadUV({x, 1.1f, .03f}, {x + 1.7f, 1.1f, .03f}, {x + 1.7f, 1.1f + h, .03f}, {x, 1.1f + h, .03f}, {u, v, u + 1.7f, v + h});
        if (!fine) continue;
        m.st = S(0x3a3a38, M_PLAIN, .6f);
        for (float q : {x - .05f, x + .82f, x + 1.7f}) m.bbox({q, 1.1f, 0}, {q + .06f, 1.1f + h, .07f}, 16);
        for (float q : {1.07f, 1.1f + h}) m.bbox({x - .05f, q, 0}, {x + 1.76f, q + .06f, .07f}, 16);
        m.st = S(0x9a9484, M_STONE, .8f, 0, .5f);
        m.bbox({x - .12f, .95f, 0}, {x + 1.83f, 1.07f, .1f}, 16);
      }
  }
  // Large walls: joints from top to bottom where they may move, a row of bricks on end at the foot of each storey
  static void wallJoints(MB &m, float w, float y0, float y1, Finish wall, uint32_t seed, float z = 0) {
    if (w < 6 || y1 - y0 < .3f) return;
    const int n = std::max(1, (int)roundf(w / (5.5f + seed % 4)));
    m.st = S(wall.col * .42f, M_PLAIN, .95f);
    for (int i = 1; i < n; i++) flatWall(m, i * w / n - .011f, i * w / n + .011f, y0 + .02f, y1 - .02f, z + .006f);
    if (wall.mat != M_BRICK) return;
    m.st = S(wall.col * .74f, M_STONE, .85f, 0, .055f);
    if (y1 - y0 > 2)
      for (float y = y0 + 1.1f; y < y1 - .6f; y += 3.6f) flatWall(m, 0, w, y, y + .2f, z + .005f);
  }
  void wallGear(MB &m, float w, float H, uint32_t seed) {  // of a school, a hall, an office at street level
    Rng r(seed * 71 + 13);
    for (float x = r.r(3, 9); x < w - 1; x += r.r(9, 17)) drainpipe(m, x, .05f, H - .1f, .1f, r.chance(.5f) ? 0x6a665e : 0x8c8a82);
    for (float x = r.r(2, 7); x < w - 2; x += r.r(8, 18)) {
      const int k = r.i(5);
      if (k == 0) louvre(m, x, .5f, .8f, .5f, 0x8a8c88);
      else if (k == 1 && H > 2.9f) backDoor(m, x, r);
      else if (k == 2) gasMeter(m, x + .4f);
      else if (H > 3) {  // a lamp for the path
        m.st = S(0x3a3c3e, M_METAL, .6f, 0, .2f);
        m.bbox({x, 2.6f, 0}, {x + .34f, 2.85f, .18f}, 16);
        m.st = S(0xffdca8, M_GLOW, .5f, .3f);
        m.bbox({x + .03f, 2.57f, .03f}, {x + .31f, 2.61f, .16f}, 16);
      }
    }
  }
  // ---- roofs ----
  void roofGear(const TownHouse &h, float y, uint32_t seed) {  // what stands there besides the large air handlers
    if (h.kind == TB_PARKADE || h.kind == TB_CANOPY) return;
    Rng r(seed * 977 + 3);
    const TownBox b = townBox(h.p, 0);
    const vec2 v{-b.u.y, b.u.x};
    const auto spot = [&](float margin, vec2 &q) {
      for (int t = 0; t < 6; t++) {
        q = b.c + b.u * (b.a * r.r(-.85f, .85f)) + v * (b.b * r.r(-.85f, .85f));
        if (townIn(h, q, margin)) return true;
      }
      return false;
    };
    MB m = mb();
    const float yaw = atan2f(b.u.y, b.u.x);
    const int n = std::min(9, 2 + (int)(b.a * b.b / 45));
    vec2 q;
    for (int i = 0; i < n; i++) {
      if (!spot(.7f, q)) continue;
      m.X = mAt({q.x, y, q.y}, yaw);
      const int k = r.i(8);
      if (k < 4) {  // vent pipes
        m.st = S(k & 1 ? 0x8e9292 : 0x4a4a4a, M_METAL, .6f, 0, .3f);
        const float H = r.r(.4f, 1.1f), R = r.r(.05f, .12f);
        m.cyl({0, 0, 0}, {0, H, 0}, R, R, 7, false);
        if (k & 1) m.cyl({0, H, 0}, {0, H + .14f, 0}, R * 2.f, R * .6f, 8);
      } else if (k < 6) {  // a small fan in a hood
        m.st = S(0xa8acaa, M_METAL, .5f, 0, .4f);
        m.bbox({-.35f, 0, -.35f}, {.35f, .35f, .35f}, 4), m.cyl({0, .35f, 0}, {0, .62f, 0}, .42f, .3f, 12);
      } else if (k == 6) {  // hatch
        m.st = S(0x6a6c6a, M_METAL, .6f, 0, .2f);
        m.bbox({-.5f, 0, -.45f}, {.5f, .38f, .45f}, 4);
      } else
        dish(m, {0, .1f, 0}, .4f, 2.f);
    }
    if (h.kind == TB_ROW && h.era != TA_NEW)  // chimneys stand on the walls between houses
      for (size_t i = 0, n_ = h.p.size(), c = 0; i < n_ && c < 3; i++) {
        const vec2 a = h.p[i], e = h.p[(i + 1) % n_], d = e - a;
        const float L = len(d);
        if (L < 7 || !r.chance(.45f)) continue;
        q = lerp(a, e, r.r(.3f, .7f));
        const vec2 in = vec2{-d.y, d.x} * (1 / L);
        q = townIn(h, q + in * .8f, .3f) ? q + in * .62f : q - in * .62f;
        if (!townIn(h, q, .45f)) continue;
        c++;
        m.X = mAt({q.x, y, q.y}, atan2f(d.y, d.x));
        m.st = S(r.chance(.6f) ? 0x9a8862 : 0x7a4438, M_BRICK, .9f, 0, .5f);
        const float H = r.r(1.3f, 2.4f), W = r.r(.35f, .6f);
        m.bbox({-W, 0, -.32f}, {W, H, .32f}, 4), m.bbox({-W - .06f, H - .3f, -.38f}, {W + .06f, H - .08f, .38f}, 0);
        m.st = S(0x9a6a50, M_PLAIN, .9f);
        for (float x : {-W * .5f, W * .5f}) m.cyl({x, H, 0}, {x, H + .32f, 0}, .11f, .09f, 8);
      }
  }
  // ---- what is lit behind the glass, and when: the real hours where the pack has them, by trading day ----
  static Finish shopGlass(const Town::Shop *s, char trade, uint32_t seed) {
    float a = 9, b = 17.5f;
    int days = 127;
    const float u = (seed * 2654435761u >> 24) / 255.f;
    if (s) {
      switch (trade | 32) {
        case 'b': a = 11, b = 26; break;
        case 'r': a = 11, b = 21 + 2.f * u; break;
        case 'p': a = 11, b = 23 + 2.f * u; break;
        case 'd': a = 7, b = 22 + 2.f * u; break;
        case 'y': a = 7, b = 17 + 4.f * u; break;
        case 'l': a = 7, b = 23; break;
        default: a = 9.5f, b = 17.5f + 3.f * u;
      }
      if (s->week >= 0 && s->week < (int)gTown.weeks.size()) {
        // Use one typical span, but never light a shop on its day off.
        days = 0;
        for (int i = 0; i < 7; i++) {
          const auto &d = gTown.weeks[s->week].day[i];
          if (d.empty()) continue;
          if (!days || i == 4) a = d.front()[0] / 60.f, b = d.back()[1] / 60.f;
          days |= 1 << i;
        }
      }
    }
    Finish f = S(0xffffff, M_SHOPWIN, sat(b / 32));  // read by interior() in renderer.h: roughness when it closes, parameter when it opens (0: never dark), glow a number of its own
    if (s && b - a > 23.8f) f.rough = 24.9f / 32, a = 0;  // day and night
    f.col.x = days / 255.f;
    f.param = std::max(.02f, a / 24), f.emis = u;
    if (!s && u < .4f) f.rough = 0, f.param = .05f, f.emis = .1f;  // to let: closes before it opens, dark at any hour
    return f;
  }
