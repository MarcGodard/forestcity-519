  // ---- what sets one real front off from the next: ornament, gear and sign parts any front takes by a key ("fronts" in tools/cities/<name>.json) ----
  // Lists: items by ",", their fields by ":". x is a share of the width, y metres over the pavement unless it says else, i counts from the left, colours rrggbb.
  // On the wall upstairs:
  // cap capc    window heads, one word or one for each row from below: hood (a shelf on two corbels) key (keystones) ped (a pointed one) brow (a bow) arc (a round blind arch over it)
  // quoin       colour of the corner stones at both ends        turret  colour of the posts on both ends of the roof edge
  // lat latc    pattern of bricks under the roof edge: diamond tooth corbel          seam   metres between the grooves of upright boards
  // pila pilac  upright strips over all floors at x,x,x         flute   colour of the ribs that fill the wall between the windows of a row
  // orn ornc    diamonds x:y:r        oculus  round windows x:y:r                    frieze  y:h:colour, plain bands
  // corn=steps  a gable of steps, how many: steps, tall         corn=crest  a round headed crest in the middle, tall, crestw its share of the width
  // bal         balconies row:i in iron, balc its colour        stairs  fire stairs x0:x1:colour       pipe  x:colour:width, a flue up the wall
  // arcade      how many blind bows side by side under the roof: n:colour
  // paint       letters painted down the wall (up with paintup): TEXT:x:y of its middle:length:size:colour
  // At the ground:
  // display     records, books or pottery in the windows of a front whose trade leaves it open
  // shirts      pairs of T-shirts hung in a window, x:upper colour:lower colour
  // paving      depth of the concrete walk from the wall across the setback
  // more        more boards x:y:w:h:back:ink:TEXT[:font], w under 0 a share of the width; TEXT "*" bright shapes, "@" a camera lens, "%" a flower print, "=" lines of small print
  // sub subc    a second line under the name, its colour        rim    colour of a thick edge round the board        tilt  degrees the letters climb        "~" in say: the emblem stands there
  // beside      share of the lettering for sub beside the name, negative to the left    carts  book carts on the pavement, x:colour
  // mark        also: cherry cards flame cup star sun clover racket           sidesign  any value: the name round the corner too
  // awnk        round (a dome, awnsay on its front) or flat (a slab); awnt: awnsay that tall on the slope of a plain one     awnings=door only over the doors          wlamp  lamps on bent arms x:y
  // flag        Canadian x:y     tubs  planters x:colour   fold  folding gate over openings i,i or all          flowers  painted round opening i:colour:colour...
  // patio       iron fence x0:x1:depth, before windows only     paras  parasols x:colour, on the patio
  // deck        height of a raised shop with steps to the door and a plinth under its patio
  // font        0 grotesque 1 slab 2 condensed 3 roman capitals; with small letters, so say wants them as they are: 4 round script 5 brush 6 comic 7 round 8 geometric 9 thin
  //             10 book roman 11 stencil 12 uncial 13 fat roman 14 felt pen
  static std::vector<std::vector<std::string>> partList(const std::string &s) {
    std::vector<std::vector<std::string>> o;
    if (s.empty()) return o;
    o.push_back({""});
    for (char c : s)
      if (c == ',') o.push_back({""});
      else if (c == ':') o.back().push_back("");
      else o.back().back() += c;
    return o;
  }
  static float partNum(const std::vector<std::string> &q, size_t i, float usual) { return i < q.size() && !q[i].empty() ? (float)atof(q[i].c_str()) : usual; }
  static unsigned partInk(const std::vector<std::string> &q, size_t i, unsigned usual) { return i < q.size() && !q[i].empty() ? (unsigned)strtoul(q[i].c_str(), nullptr, 16) : usual; }
  static void lozenge(MB &m, float x, float y, float a, float b, float z) { m.quad({x, y - b, z}, {x + a, y, z}, {x, y + b, z}, {x - a, y, z}); }
  // Flat bow of w, from its foot at y, t thick
  static void bow(MB &m, float x, float y, float w, float rise, float t, float z, int n = 8) {
    const auto at = [&](int i, float k) { const float a = PI * i / n; return vec3{x - (w * .5f + k) * cosf(a), y + (rise + k) * sinf(a), z}; };
    for (int i = 0; i < n; i++) m.quad(at(i, 0), at(i + 1, 0), at(i + 1, t), at(i, t));
  }
  struct Pane_ {  // a window upstairs
    int row, i;
    float x, y, w, h;
    bool arch;
  };
  static void roundCrest(MB &m, float c, float top, float r, float h, unsigned col, bool fine, bool ornaments) {
    const float s = std::min(h * .45f, .7f);
    const int N = fine ? 8 : 4;
    const auto at = [&](int i) { const float a = PI * lerp(.22f, .78f, (float)i / N), e = PI * .22f; return vec2{c - r * cosf(a) / cosf(e), top + s + (h - s) * (sinf(a) - sinf(e)) / (1 - sinf(e))}; };
    m.st = S(col, M_STONE, .8f, 0, .5f);
    flatWall(m, c - r, c + r, top, top + s, .12f);
    m.quad({c + r, top, -.3f}, {c - r, top, -.3f}, {c - r, top + s, -.3f}, {c + r, top + s, -.3f});
    for (float q : {-1.f, 1.f}) m.bbox({c + q * r - .02f, top, -.3f}, {c + q * r + .02f, top + s, .12f}, 48);
    for (int i = 0; i < N; i++) {
      const vec2 a = at(i), b = at(i + 1);
      m.quad({a.x, top + s, .12f}, {b.x, top + s, .12f}, {b.x, b.y, .12f}, {a.x, a.y, .12f});
      m.quad({b.x, top + s, -.3f}, {a.x, top + s, -.3f}, {a.x, a.y, -.3f}, {b.x, b.y, -.3f});
    }
    m.st = S(hex(rgb(col) * .82f), M_STONE, .8f, 0, .5f);
    for (int i = 0; i < N; i++) {
      const vec2 a = at(i), b = at(i + 1);
      m.quad({b.x, b.y, .22f}, {a.x, a.y, .22f}, {a.x, a.y, -.32f}, {b.x, b.y, -.32f});
      m.quad({b.x, b.y, -.32f}, {a.x, a.y, -.32f}, {a.x, a.y + .16f, -.32f}, {b.x, b.y + .16f, -.32f});
      m.quad({a.x, a.y, .22f}, {b.x, b.y, .22f}, {b.x, b.y + .16f, .22f}, {a.x, a.y + .16f, .22f});
      m.quad({a.x, a.y + .16f, .22f}, {b.x, b.y + .16f, .22f}, {b.x, b.y + .16f, -.32f}, {a.x, a.y + .16f, -.32f});
    }
    if (fine && ornaments)
      for (float q : {-1.f, 1.f}) disc(m, c + q * (r + .22f), top + .24f, .24f, .1f, m.st, 10), m.bbox({c + q * (r + .22f) - .2f, top, -.3f}, {c + q * (r + .22f) + .2f, top + .3f, .06f}, 0);
  }
  void frontParts(MB &m, const TownLook &k, float w, float G, float total, float top, const std::vector<Pane_> &win, bool fine) {
    const unsigned trim = k.ink("trim", 0xd8ccb4), wall = k.ink("wall", 0xb8a884), cor = k.ink("cor", 0x3c3632);
    const auto stone = [&](unsigned c) { m.st = S(c, M_STONE, .8f, 0, .5f); };
    // what gives the front its colours goes on from afar too
    if (k.has("quoin")) {
      stone(k.ink("quoin", 0));
      if (!fine)
        for (float x : {.02f, w - .44f}) flatWall(m, x, x + .42f, G, top - .4f, .05f);
      else
        for (int i = 0, n = (int)((top - .5f - G) / .56f); i < n; i++) {
          const float b = i & 1 ? .34f : .58f, y = G + .06f + i * .56f;
          m.bbox({.01f, y, 0}, {b, y + .48f, .09f}, 16), m.bbox({w - b, y, 0}, {w - .01f, y + .48f, .09f}, 16);
        }
    }
    for (auto &q : partList(k.get("frieze"))) stone(partInk(q, 2, cor)), m.bbox({.02f, partNum(q, 0, top - 1), 0}, {w - .02f, partNum(q, 0, top - 1) + partNum(q, 1, .3f), .06f}, 16);
    if (k.has("pila")) {
      const unsigned c = k.ink("pilac", trim);
      for (auto &q : partList(k.get("pila"))) {
        const float x = clampf(partNum(q, 0, 0) * w, .3f, w - .3f);
        stone(c);
        m.bbox({x - .2f, G + .05f, 0}, {x + .2f, top - .45f, .15f}, 16);
        if (!fine) continue;
        m.bbox({x - .28f, top - .75f, 0}, {x + .28f, top - .45f, .22f}, 16), m.bbox({x - .26f, G + .05f, 0}, {x + .26f, G + .35f, .2f}, 16);
        stone(hex(rgb(c) * .72f));
        for (float d : {-.09f, .09f}) flatWall(m, x + d - .02f, x + d + .02f, G + .5f, top - .9f, .156f);
      }
    }
    if (k.has("paint"))
      for (auto &q : partList(k.get("paint"))) {
        MB o = m;
        mat4 t = mTrans({partNum(q, 1, .5f) * w, partNum(q, 2, G + 3), 0});
        const float direction = k.has("paintup") ? 1.f : -1.f;
        const vec3 a{0, direction, 0}, b{-direction, 0, 0}, n{0, 0, 1};
        for (int i = 0; i < 3; i++) t.m[i] = (&a.x)[i], t.m[4 + i] = (&b.x)[i], t.m[8 + i] = (&n.x)[i];
        o.X = m.X * t;
        shopName(o, q[0].c_str(), (int)k.num("font", 0), 0, 0, fine ? .16f : .3f, partNum(q, 3, 4), partNum(q, 4, .8f), partInk(q, 5, 0x1c1c1e));
      }
    for (auto &q : partList(k.get("pipe"))) {
      const float x = partNum(q, 0, .5f) * w, r = partNum(q, 2, .4f) * .5f;
      m.st = S(partInk(q, 1, 0x2a2a2c), M_METAL, .6f, 0, .3f);
      m.bbox({x - r, G - .6f, 0}, {x + r, top + .9f, 2 * r}, fine ? 0 : 16);
    }
    if (const std::string corn = k.get("corn"); corn == "steps") {
      const int n = std::max(1, (int)k.num("steps", 3));
      const float h = k.num("tall", 1.4f) / n;
      for (int i = 0; i < n; i++) {
        const float a = w * .5f * (i + 1) / (n + 1.6f), y = top + i * h;
        m.st = townMat(k, wall, "brick");
        m.bbox({a, y, -.3f}, {w - a, y + h, .02f}, 4 | 8);
        stone(cor);
        const float in = i + 1 < n ? w * .5f * (i + 2) / (n + 1.6f) : 0;  // coping, only where one sees it
        if (in > 0) m.bbox({a - .05f, y + h, -.34f}, {in, y + h + .12f, .1f}, 4), m.bbox({w - in, y + h, -.34f}, {w - a + .05f, y + h + .12f, .1f}, 4);
        else m.bbox({a - .05f, y + h, -.34f}, {w - a + .05f, y + h + .12f, .1f}, 4);
      }
    } else if (corn == "crest") {
      roundCrest(m, w * .5f, top, w * k.num("crestw", .5f) * .5f, k.num("tall", 1.6f), k.ink("crestc", cor), fine, true);
    }
    if (k.has("marqueelights") && w > 9) {
      const float c = w * .5f;
      stone(k.ink("crestc", cor));
      for (float s : {-1.f, 1.f}) {
        const float x = c + 2.98f * s;
        m.bbox({x - 1.27f, top - .12f, -.3f}, {x + 1.27f, top + .44f, .1f}, 0);
        m.bbox({x - .45f, top + .42f, -.3f}, {x + .45f, top + .82f, .1f}, 0);
        m.bbox({x - .5f, top + .82f, -.32f}, {x + .5f, top + .94f, .16f}, 0);
        m.cyl({x, top + .94f, -.11f}, {x, top + 1.28f, -.11f}, .21f, .13f, 8);
        m.ball({x, top + 1.47f, -.11f}, {.19f, .29f, .19f}, 8, 5);
        if (fine) {
          const float u = c + 1.65f * s;
          disc(m, u, top + .31f, .38f, .18f, m.st, 12);
          disc(m, u, top + .31f, .22f, .21f, S(0x847667, M_STONE, .88f), 12);
          stone(k.ink("crestc", cor));
        }
      }
    }
    if (k.has("turret"))
      for (float x : {.36f, w - .36f}) {
        stone(k.ink("turret", 0));
        m.bbox({x - .26f, top - 1.1f, -.3f}, {x + .26f, top + .45f, .26f}, 0);
        m.bbox({x - .34f, top + .45f, -.38f}, {x + .34f, top + .6f, .34f}, 0), m.bbox({x - .17f, top + .6f, -.2f}, {x + .17f, top + .9f, .17f}, 4);
      }
    if (!fine) return;
    const std::string cap = k.get("cap");
    if (!cap.empty()) {
      const auto list = partList(cap);
      const unsigned c = k.ink("capc", trim);
      for (auto &q : win) {
        const std::string &s = list[std::min<size_t>(q.row, list.size() - 1)][0];
        const float t = q.y + q.h, a = q.x - q.w * .5f, b = q.x + q.w * .5f;
        stone(c);
        if (s == "hood" || s == "ped") {
          m.bbox({a - .24f, t + .2f, 0}, {b + .24f, t + .36f, .34f}, 16), m.bbox({a - .1f, t + .02f, 0}, {b + .1f, t + .2f, .14f}, 16);
          for (float x : {a - .2f, b + .04f}) m.bbox({x, t - .12f, 0}, {x + .16f, t + .2f, .24f}, 16);
          if (s == "ped") {
            const float h = q.w * .3f + .12f, y = t + .36f;
            m.quad({a - .24f, y, .2f}, {b + .24f, y, .2f}, {q.x, y + h, .2f}, {q.x, y + h, .2f});
            for (float e : {-1.f, 1.f}) {
              const float x = e < 0 ? a - .28f : b + .28f;
              const vec3 A{x, y, .34f}, B{q.x, y + h, .34f}, U{0, .13f, 0}, D{0, 0, -.34f};
              if (e < 0) m.quad(A, B, B + U, A + U), m.quad(A + U, B + U, B + U + D, A + U + D);
              else m.quad(B, A, A + U, B + U), m.quad(B + U, A + U, A + U + D, B + U + D);
            }
          }
        } else if (s == "key") {
          m.bbox({q.x - .12f, t - .04f, 0}, {q.x + .12f, t + .42f, .19f}, 16);
          if (!q.arch)
            for (float x : {a - .12f, b - .16f}) m.bbox({x, t - .02f, 0}, {x + .28f, t + .3f, .15f}, 16);
        } else if (s == "brow") {
          if (q.arch) {
            bow(m, q.x, t - q.w * .5f, q.w + .3f, q.w * .5f + .15f, .15f, .13f);
            for (float x : {a - .34f, b + .1f}) m.bbox({x, t - q.w * .5f - .14f, 0}, {x + .24f, t - q.w * .5f, .16f}, 16);
          } else
            bow(m, q.x, t + .06f, q.w + .24f, .24f, .17f, .16f, 6);
        } else if (s == "arc") {
          bow(m, q.x, t + .3f, q.w + .1f, q.w * .5f + .05f, .24f, .11f);
          for (float x : {a - .29f, b + .05f}) m.bbox({x, t + .06f, 0}, {x + .24f, t + .3f, .16f}, 16);
        }
      }
    }
    if (k.has("flute")) {
      stone(k.ink("flute", 0));
      for (size_t i = 0; i + 1 < win.size(); i++)
        if (win[i].row == win[i + 1].row)
          for (float a = win[i].x + win[i].w * .5f + .04f, b = win[i + 1].x - win[i + 1].w * .5f - .04f, p = (b - a) / std::max(2.f, roundf((b - a) / .17f)), x = a; x < b - .05f; x += p) m.bbox({x, win[i].y - .1f, 0}, {x + p * .5f, win[i].y + win[i].h + .16f, .24f}, 16);
    }
    if (k.has("seam")) {
      m.st = S(rgb(wall) * .62f, M_PLAIN, .9f);
      for (float x = k.num("seam", .4f); x < w - .1f; x += std::max(.2f, k.num("seam", .4f)))
        if (std::none_of(win.begin(), win.end(), [&](const Pane_ &q) { return fabsf(q.x - x) < q.w * .5f + .14f; })) flatWall(m, x - .014f, x + .014f, G + .1f, top - .35f, .028f);
    }
    if (const std::string s = k.get("lat"); !s.empty()) {
      const float y = top - (k.is("corn", "bracket") ? 1.55f : k.is("corn", "none") ? .75f : .95f);
      stone(k.ink("latc", hex(rgb(wall) * .7f)));
      if (s == "diamond")
        for (float p = .5f, x = p; x < w - .3f; x += p) lozenge(m, x, y + .2f, .2f, .2f, .034f);
      else if (s == "tooth")
        for (float x = .2f; x < w - .3f; x += .34f) m.bbox({x, y + .1f, 0}, {x + .17f, y + .34f, .1f}, 16);
      else {
        m.bbox({.05f, y + .42f, 0}, {w - .05f, y + .56f, .2f}, 16);
        for (float x = .18f; x < w - .3f; x += .5f) m.bbox({x, y, 0}, {x + .2f, y + .42f, .16f}, 16);
      }
    }
    for (auto &q : partList(k.get("arcade"))) {
      const int n = std::max(1, (int)partNum(q, 0, 4));
      const float p = (w - .3f) / n, r = p * .5f - .2f, y = top - r - .75f;
      stone(partInk(q, 1, trim));
      for (int i = 0; i < n; i++) {
        const float x = .15f + (i + .5f) * p;
        bow(m, x, y, 2 * r, r, .2f, .14f);
        m.bbox({x - p * .5f, y - r * .7f, 0}, {x - r, y, .18f}, 16), m.bbox({x + r, y - r * .7f, 0}, {x + p * .5f, y, .18f}, 16);
      }
      m.bbox({.05f, top - .5f, 0}, {w - .05f, top - .3f, .16f}, 16);
    }
    for (auto &q : partList(k.get("orn"))) stone(k.ink("ornc", trim)), lozenge(m, partNum(q, 0, .5f) * w, partNum(q, 1, G + 3), partNum(q, 2, .2f), partNum(q, 2, .2f), .1f);
    for (auto &q : partList(k.get("oculus"))) {
      const float x = partNum(q, 0, .5f) * w, y = partNum(q, 1, top - .5f), r = partNum(q, 2, .45f), z = partNum(q, 3, .1f);
      disc(m, x, y, r + .16f, z, S(trim, M_STONE, .8f, 0, .5f), 18), disc(m, x, y, r, z + .03f, S(0x39464e, M_PLAIN, .12f), 18);
    }
    const Finish iron = S(k.ink("balc", 0x1c1d1f), M_METAL, .5f, 0, .4f);
    for (auto &q : partList(k.get("bal")))
      for (auto &p : win)
        if (p.row == (int)partNum(q, 0, 0) && p.i == (int)partNum(q, 1, 0)) {
          const float a = p.x - p.w * .5f - .3f, b = p.x + p.w * .5f + .3f, y = p.y - .16f, d = .72f, u = y + .95f;
          m.st = iron;
          m.bbox({a, y - .08f, .05f}, {b, y, d}, 0);
          m.bbox({a, u, d - .04f}, {b, u + .05f, d}, 0);
          for (float x : {a, b - .04f}) m.bbox({x, u, .02f}, {x + .04f, u + .05f, d}, 0);
          for (float x = a; x < b; x += .13f) m.bbox({x, y, d - .025f}, {x + .02f, u, d - .005f}, 12);
          for (float x : {a, b - .02f})
            for (float z = .16f; z < d - .1f; z += .16f) m.bbox({x, y, z}, {x + .02f, u, z + .02f}, 12);
          for (float x : {a + .1f, b - .16f}) m.quad({x, y - .7f, .03f}, {x + .06f, y - .7f, .03f}, {x + .06f, y - .08f, d - .1f}, {x, y - .08f, d - .1f});
          hold(m, {a, y - .08f, 0}, {b, y, d}, SF_METAL);
        }
    for (auto &q : partList(k.get("stairs"))) {
      const float a = partNum(q, 0, .1f) * w, b = partNum(q, 1, .9f) * w, d = .75f;  // no deeper: holeCut takes what stands .8 m off a wall
      std::vector<float> y;  // of the landings, a hand under the windows
      for (auto &p : win)
        if (y.size() <= (size_t)p.row) y.push_back(p.y - .3f);
      m.st = S(partInk(q, 2, 0x5c3a2c), M_METAL, .65f, 0, .3f);
      for (size_t i = 0; i < y.size(); i++) {
        const bool r = i & 1;
        const float p0 = r ? b - 1.7f : a, p1 = r ? b : a + 1.7f, u = y[i] + .95f;
        m.bbox({p0, y[i] - .07f, .04f}, {p1, y[i], d}, 0);
        m.bbox({p0, u, d - .05f}, {p1, u + .05f, d}, 0), m.bbox({p0, y[i] + .5f, d - .04f}, {p1, y[i] + .53f, d - .01f}, 0);
        for (float x = p0; x <= p1 - .02f; x += (p1 - p0 - .04f) / 4) m.bbox({x, y[i], d - .045f}, {x + .035f, u, d - .01f}, 12);
        for (float x : {p0, p1 - .04f}) m.bbox({x, u, .04f}, {x + .04f, u + .05f, d}, 0);
        hold(m, {p0, y[i] - .07f, 0}, {p1, y[i], d}, SF_METAL);
        if (i + 1 >= y.size()) continue;
        const vec3 A{r ? p0 : p1, y[i], 0}, B{r ? a + 1.7f : b - 1.7f, y[i + 1], 0};  // up to the next one
        for (float z : {.18f, d - .16f}) {
          const vec3 o{0, 0, z}, t{0, 0, .05f}, h{0, .2f, 0}, H{0, .95f, 0}, e{0, .05f, 0};
          for (auto [l, g] : {std::pair<vec3, vec3>{vec3{}, h}, {H, e}}) m.quad(A + o + t + l, B + o + t + l, B + o + t + l + g, A + o + t + l + g), m.quad(B + o + l, A + o + l, A + o + l + g, B + o + l + g);
        }
        for (int s = 1, n = std::max(3, (int)((B.y - A.y) / .3f)); s < n; s++) {
          const vec3 c = lerp(A, B, (float)s / n);
          m.bbox({c.x - .11f, c.y, .2f}, {c.x + .11f, c.y + .03f, d - .14f}, 0);
        }
      }
      if (!y.empty()) m.bbox({a + .2f, y[0] - 1.6f, d - .3f}, {a + .24f, y[0], d - .26f}, 0), m.bbox({a + .6f, y[0] - 1.6f, d - .3f}, {a + .64f, y[0], d - .26f}, 0);
    }
  }
  // Emblems of plain shapes, r their half height. None is anybody's.
  static void emblem(MB &m, const std::string &s, float x, float y, float r, float z, const Finish &f, const Finish &in) {
    m.st = f;
    if (s == "diamond") disc(m, x, y, r, z, f, 4);
    else if (s == "leaf") m.quad({x, y - r, z}, {x + r * .6f, y - r * .1f, z}, {x, y + r, z}, {x - r * .6f, y - r * .1f, z});
    else if (s == "dollar") {
      shopName(m, "S", 0, x, y, z, 2 * r, 2 * r / letterW('S'), hex(f.col));
      m.st = f;
      flatWall(m, x - .075f * r, x + .075f * r, y - 1.26f * r, y + 1.26f * r, z + .007f);
    } else if (s == "clover") {
      for (vec2 q : {vec2{0, .45f}, vec2{-.48f, -.18f}, vec2{.48f, -.18f}}) disc(m, x + q.x * r, y + q.y * r, r * .5f, z, f, 12);
      m.quad({x - r * .28f, y - r, z}, {x + r * .28f, y - r, z}, {x + r * .06f, y + r * .1f, z}, {x - r * .06f, y + r * .1f, z});
    } else if (s == "cherry") {
      for (float q : {-.46f, .42f}) {
        const float v = q < 0 ? -.42f : -.55f;
        disc(m, x + q * r, y + v * r, r * .42f, z, f, 14);
        m.st = f, m.quad({x + r * (q - .05f), y + r * (v + .3f), z}, {x + r * (q + .06f), y + r * (v + .3f), z}, {x + r * .2f, y + r * .95f, z}, {x + r * .08f, y + r * .95f, z});
      }
      m.quad({x + r * .14f, y + r * .95f, z}, {x + r * .4f, y + r * .5f, z}, {x + r * .95f, y + r * .6f, z}, {x + r * .6f, y + r * .95f, z});
    } else if (s == "cards") {
      for (int i = 0; i < 3; i++) {
        const float a = (i - 1) * -.32f, c = cosf(a), n = sinf(a), q = z + i * .006f;
        const auto at = [&](float u, float v, float e) { return vec3{x + (i - 1) * r * .34f + (u * c - v * n) * r, y + (u * n + v * c) * r, q + e}; };
        m.st = in, m.quad(at(-.5f, -.8f, 0), at(.5f, -.8f, 0), at(.5f, .8f, 0), at(-.5f, .8f, 0));
        m.st = f, m.quad(at(-.42f, -.72f, .003f), at(.42f, -.72f, .003f), at(.42f, .72f, .003f), at(-.42f, .72f, .003f));
      }
      m.st = in, lozenge(m, x + r * .3f, y, r * .2f, r * .34f, z + .02f);
    } else if (s == "charcoal") {
      // The little orange and yellow flame to the right of Val's name.
      auto fire = [&](float scale, float y0, float depth, Finish ink) {
        const vec2 outline[] = {{0,-.97f},{.35f,-.86f},{.56f,-.57f},{.59f,.18f},
                                {.36f,.02f},{.31f,.46f},{-.07f,.98f},{.02f,.48f},
                                {-.17f,.13f},{-.42f,.4f},{-.57f,-.18f},{-.51f,-.62f},{-.29f,-.88f},{0,-.97f}};
        auto at = [&](vec2 a) { return vec3{x + a.x * scale, y0 + a.y * scale, depth}; };
        m.st = ink;
        for (int i = 0; i < 13; ++i)
          m.quad(at({0, -.4f}), at(outline[i]), at(outline[i + 1]), at({0, -.4f}));
      };
      fire(r, y, z, f);
      fire(.559f * r, y - .314f * r, z + .008f, in);
    } else if (s == "racquets" || s == "strung") {
      const float n = s == "racquets" ? -.418f : 0.f, c = sqrtf(1 - n * n);
      auto pt = [&](float a, float b) {
        return vec3{x + r * (c * a + n * b), y + r * (c * b - n * a), z};
      };
      auto rim = [&](int i) { return pt(.401f * cosf(TAU * i / 24), .493f + .502f * sinf(TAU * i / 24)); };
      m.st = f;
      for (int i = 0; i < 24; ++i) strip(m, rim(i), rim(i + 1), {0, 0, 1}, r * .072f);
      for (float d : {-.241f, .241f}) strip(m, pt(d, .095f), pt(0, -.336f), {0, 0, 1}, .061f * r);
      strip(m, pt(0, -.29f), pt(0, -1.018f), {0, 0, 1}, r * .114f);
      m.st = S(0x685e57, M_PLAIN, .7f);
      for (int i = -3; i <= 3; ++i) {
        const float t = i * .24f, a = sqrtf(1 - t * t);
        strip(m, pt(.39f * t, .493f - .49f * a), pt(.39f * t, .493f + .49f * a), {0, 0, 1}, .016f * r);
        strip(m, pt(-.39f * a, .493f + .49f * t), pt(.39f * a, .493f + .49f * t), {0, 0, 1}, .016f * r);
      }
    } else if (s == "flame") {
      for (auto [q, e] : {std::pair<float, const Finish *>{1.f, &f}, {.5f, &in}}) {
        const float b = y - r + (1 - q) * r * .15f, o = q < 1 ? .004f : 0;
        m.st = *e;
        m.quad({x, b, z + o}, {x + r * .62f * q, b + r * .6f * q, z + o}, {x + r * .1f * q, b + 2 * r * q, z + o}, {x - r * .6f * q, b + r * .7f * q, z + o});
        m.quad({x + r * .1f * q, b + r * .1f * q, z + o}, {x + r * .66f * q, b + r * .6f * q, z + o}, {x + r * .55f * q, b + r * 1.35f * q, z + o}, {x, b + r * q, z + o});
      }
    } else if (s == "cup") {
      m.quad({x - r * .5f, y - r * .7f, z}, {x + r * .3f, y - r * .7f, z}, {x + r * .5f, y + r * .3f, z}, {x - r * .7f, y + r * .3f, z});
      disc(m, x + r * .6f, y - r * .1f, r * .32f, z - .004f, f, 12), disc(m, x + r * .6f, y - r * .1f, r * .16f, z - .002f, in, 10);
      m.st = f;
      for (float q : {-.35f, .05f}) m.quad({x + r * q, y + r * .45f, z}, {x + r * (q + .1f), y + r * .45f, z}, {x + r * (q + .22f), y + r * .95f, z}, {x + r * (q + .12f), y + r * .95f, z});
    } else if (s == "racket") {  // leans to the right, a ball beside it
      const float c = .82f, n = .57f;
      const auto at = [&](float u, float v, float e) { return vec3{x + (u * c + v * n) * r, y + (v * c - u * n) * r, z + e}; };
      for (auto [size, e] : {std::pair<float, const Finish *>{1.f, &f}, {.78f, &in}}) {
        const float q = size;  // clang 14 lets no lambda take a part of a pair
        const float o = q < 1 ? .004f : 0;
        m.st = *e;
        for (int i = 0; i < 14; i += 2) {
          const auto rim = [&](int j) { return at(.44f * q * sinf(TAU * j / 14), .48f + .6f * q * cosf(TAU * j / 14), o); };
          m.quad(at(0, .48f, o), rim(i + 2), rim(i + 1), rim(i));
        }
      }
      m.st = f;
      for (float q : {-.2f, 0.f, .2f}) m.quad(at(q - .015f, .04f, .008f), at(q + .015f, .04f, .008f), at(q + .015f, .92f, .008f), at(q - .015f, .92f, .008f));
      for (float q : {.2f, .4f, .6f, .8f}) m.quad(at(-.32f, q - .015f, .008f), at(.32f, q - .015f, .008f), at(.32f, q + .015f, .008f), at(-.32f, q + .015f, .008f));
      m.quad(at(-.07f, -1.15f, 0), at(.07f, -1.15f, 0), at(.07f, -.08f, 0), at(-.07f, -.08f, 0));
      disc(m, x + r * .62f, y - r * .5f, r * .16f, z, f, 10);
    } else if (s == "star" || s == "sun") {
      const int n = s == "star" ? 5 : 10;
      for (int i = 0; i < n; i++) {
        const float a = PI * .5f + TAU * i / n, b = PI / n;
        const float q = s == "star" ? .4f : .62f;
        m.quad({x, y, z}, {x + r * q * cosf(a - b), y + r * q * sinf(a - b), z}, {x + r * cosf(a), y + r * sinf(a), z}, {x + r * q * cosf(a + b), y + r * q * sinf(a + b), z});
      }
      if (n > 5) disc(m, x, y, r * .5f, z + .004f, in, 14);
    } else {
      disc(m, x, y, r, z, f, 20);
      if (s == "ring") disc(m, x, y, r * .78f, z + .02f, in, 20), disc(m, x, y, r * .5f, z + .04f, f, 16);
    }
  }
  static void cardPicture(MB &m, float x, float y, float w, float h, float z, uint32_t seed) {  // from the street one sees that it is gay, not what it shows
    static const unsigned c[] = {0xd8403a, 0xf0c030, 0x3a78b8, 0x48a060, 0xf0e8d8, 0xe07838, 0x7a4a90, 0x1c1c20};
    Rng r(seed);
    for (int i = 0, n = clampi((int)(w * h * 9), 5, 22); i < n; i++) {
      const float s = std::min(w, h) * r.r(.12f, .24f), u = x + r.r(-.5f, .5f) * (w - 2 * s), v = y + r.r(-.5f, .5f) * (h - 2 * s);
      const Finish f = S(c[r.i(8)], M_PLAIN, .55f);
      if (r.chance(.45f)) disc(m, u, v, s, z + i * .0012f, f, 9);
      else m.st = f, m.quad({u - s, v - s * .8f, z + i * .0012f}, {u + s, v - s * .6f, z + i * .0012f}, {u + s * .8f, v + s, z + i * .0012f}, {u - s * .7f, v + s * .8f, z + i * .0012f});
    }
  }
  // Part of a mural, h high about y: a winding ribbon in its colour, leaves and flowers round it
  static void muralBand(MB &m, float w, float y, float h, unsigned c, unsigned back, uint32_t seed, bool fine) {
    static const unsigned bloom[] = {0xf0b63c, 0xe05a6c, 0xf2ede0, 0x58a05c, 0x4aa0b8, 0xe07c3a};
    Rng r(seed);
    const float t = h * .15f, turns = std::max(1.f, roundf(w / (h * 2.6f))), at = r.r(0, TAU);
    const auto mid = [&](float x) { return y + h * .27f * sinf(at + x * TAU * turns / w); };
    if (fine)
      for (int i = 0, n = clampi((int)(w * h * 1.1f), 6, 26); i < n; i++) {
        const float x = (r.r(-.5f, .5f)) * (w - h * .3f), s = h * r.r(.07f, .13f), v = y + r.r(-.5f, .5f) * (h - 2.2f * s), z = .012f + i * .0008f;
        const unsigned b = bloom[r.i(6)];
        if (r.chance(.4f)) {
          m.st = S(rgb(b == back ? 0xf2ede0 : 0x4c8a54), M_PLAIN, .85f);
          lozenge(m, x, v, s * .55f, s * 1.3f, z);
        } else {
          for (int p = 0; p < 5; p++) disc(m, x + s * .62f * cosf(TAU * p / 5), v + s * .62f * sinf(TAU * p / 5), s * .46f, z, S(b, M_PLAIN, .85f), 7);
          disc(m, x, v, s * .36f, z + .0006f, S(b == 0xf0b63c ? 0x6a3a24 : 0xf0c84a, M_PLAIN, .85f), 7);
        }
      }
    m.st = S(c, M_PLAIN, .85f);
    const int n = (int)turns * (fine ? 12 : 6);
    for (int i = 0; i < n; i++) {
      const float a = lerp(-.5f, .5f, (float)i / n) * w, b = lerp(-.5f, .5f, (i + 1.f) / n) * w, u = mid(a), v = mid(b);
      m.quad({a, u - t, .036f}, {b, v - t, .036f}, {b, v + t, .036f}, {a, u + t, .036f});
    }
  }
  // Painted flowers along the edge of opening no, way: its outline from the pavement round to the pavement
  static void flowersRound(MB &m, const Dress &k, int no, const std::vector<vec2> &way, uint32_t seed) {
    for (auto &q : partList(k.get("flowers"))) {
      if ((int)partNum(q, 0, 0) != no || q.size() < 3) continue;
      float all = 0, at = 0;
      for (size_t i = 1; i < way.size(); i++) all += len(way[i] - way[i - 1]);
      Rng r(seed + 91);
      const int n = clampi((int)(all / .17f), 10, 64);
      size_t i = 1;
      for (int j = 0; j < n; j++) {
        const float t = all * (j + .5f) / n;
        while (i + 1 < way.size() && at + len(way[i] - way[i - 1]) < t) at += len(way[i] - way[i - 1]), i++;
        const vec2 d = way[i] - way[i - 1];
        const float L = std::max(.01f, len(d)), R = r.r(.11f, .2f), o = r.r(.04f, .3f);
        const vec2 c = way[i - 1] + d * ((t - at) / L) + vec2{-d.y, d.x} * (o / L);
        disc(m, c.x, c.y, R, .036f + j * .0004f, S(partInk(q, 1 + r.i((int)q.size() - 1), 0xd04a70), M_PLAIN, .8f), 7);
        if (j % 3 == 0) disc(m, c.x, c.y, R * .4f, .064f, S(partInk(q, 1 + (j / 3) % (q.size() - 1), 0xf0c84a), M_PLAIN, .8f), 6);
      }
    }
  }
  static void wallLamps(MB &m, const Dress &k, float x0, float w) {
    for (auto &q : partList(k.get("wlamp"))) {
      const float x = x0 + partNum(q, 0, .5f) * w, y = partNum(q, 1, 4.2f);
      m.st = S(0x1c1d1f, M_METAL, .5f, 0, .4f);
      m.bbox({x - .015f, y, 0}, {x + .015f, y + .03f, .5f}, 16), m.bbox({x - .015f, y - .2f, .47f}, {x + .015f, y, .5f}, 8);
      m.quad({x - .17f, y - .34f, .62f}, {x + .17f, y - .34f, .62f}, {x + .05f, y - .2f, .5f}, {x - .05f, y - .2f, .5f});
      for (float s : {-1.f, 1.f}) {
        const vec3 A{x + s * .17f, y - .34f, .36f}, B{x + s * .17f, y - .34f, .62f}, C{x + s * .05f, y - .2f, .5f};
        s < 0 ? m.quad(A, B, C, C) : m.quad(B, A, C, C);
      }
      m.st = S(0xffd9a0, M_GLOW, .5f, .16f);
      m.bbox({x - .08f, y - .37f, .42f}, {x + .08f, y - .33f, .56f}, 8);
    }
  }
  void groundParts(MB &m, const Dress &k, const std::vector<Bay_> &bay, float x0, float w, float H, float proud, int font, uint32_t seed) {
    for (auto &q : partList(k.get("shirts"))) {
      const float x = x0 + partNum(q, 0, .5f) * w;
      for (const auto &b : bay) {
        if (b.k != 'w' || x < b.a + .45f || x > b.b - .45f) continue;
        const float top = H - .17f;
        m.st = S(0x34302e, M_METAL, .6f);
        flatWall(m, x - .009f, x + .009f, top - .85f, H, -.15f);
        for (int i = 0; i < 2; ++i) {
          const float y = top - .84f * i, z = -.135f;
          m.st = S(partInk(q, 1 + i, 0x444448), M_CLOTH, .9f);
          flatWall(m, x - .24f, x + .24f, y - .73f, y - .08f, z);
          m.quad({x - .24f, y - .08f, z}, {x + .24f, y - .08f, z}, {x + .1f, y, z}, {x - .1f, y, z});
          m.quad({x - .42f, y - .27f, z}, {x - .31f, y - .35f, z}, {x - .24f, y - .23f, z}, {x - .24f, y - .08f, z});
          m.quad({x + .24f, y - .23f, z}, {x + .31f, y - .35f, z}, {x + .42f, y - .27f, z}, {x + .24f, y - .08f, z});
          m.st = S(0x242428, M_CLOTH, .9f);
          m.quad({x - .04f, y - .06f, z + .005f}, {x + .04f, y - .06f, z + .005f}, {x + .1f, y, z + .005f}, {x - .1f, y, z + .005f});
        }
      }
    }
    if (const float d = k.num("paving", 0); d > 0) {
      m.st = S(0xb4aca0, M_SIDEWALK, .9f);
      m.bbox({x0, -.14f, 0}, {x0 + w, .018f, d}, 4);
    }
    if (const float d = k.num("entrypad", 0); d > 0) {
      m.st = S(0xaba69c, M_SIDEWALK, .86f);
      m.bbox({x0, -.25f, 0}, {x0 + w, k.num("padtop", .045f), d}, 16);
    }
    for (auto &q : partList(k.get("more"))) {
      const float bw = partNum(q, 2, 1) * (partNum(q, 2, 1) < 0 ? -w : 1), bh = partNum(q, 3, .6f), x = x0 + clampf(partNum(q, 0, .5f) * w, bw * .5f, w - bw * .5f), y = partNum(q, 1, 3), z = std::max(.1f, proud) + .05f;
      m.st = S(partInk(q, 4, 0xe8e4d8), M_PLAIN, .55f);
      m.bbox({x - bw * .5f, y, 0}, {x + bw * .5f, y + bh, z}, 16);
      if (q.size() < 7 || q[6].empty()) continue;
      if (q[6] == "*") cardPicture(m, x, y + bh * .5f, bw - .08f, bh - .08f, z + .006f, seed + (uint32_t)(x * 31));
      else if (q[6] == "%") {
        const float r = std::min(bw, bh) * .46f;
        const Finish petals = S(partInk(q, 5, 0xf0a840), M_PLAIN, .65f);
        for (int i = 0; i < 3; i++) {
          const float cx = x + (i - 1) * (bw * .5f - .63f * r), cy = y + bh * (i == 1 ? .5f : i ? .33f : .67f);
          const float size = r * (i == 1 ? 1 : .61f), face = z + .006f + (i == 1 ? .014f : 0);
          for (int j = 0; j < 8; j++) {
            const float a = j * TAU / 8 + i;
            disc(m, cx + .63f * size * cosf(a), cy + .63f * size * sinf(a), .36f * size, face, petals, 10);
          }
          disc(m, cx, cy, .41f * size, face + .006f, S(0x722638, M_PLAIN, .6f), 14);
          disc(m, cx, cy, .29f * size, face + .01f, S(0xffbf32, M_PLAIN, .6f), 12);
        }
      } else if (q[6] == "@") {
        const float r = std::min(bw, bh) * .46f, cy = y + bh * .5f;
        const auto lens = [&](float size, float depth, unsigned c) { disc(m, x, cy, size * r, z + depth, S(c, M_PLAIN, .4f), 24); };
        lens(1, .005f, 0x191a1f);
        lens(.91f, .01f, 0x868a8b);
        lens(.87f, .015f, 0x25252a);
        lens(.72f, .02f, 0x0c0c10);
        lens(.61f, .025f, 0x213c50);
        lens(.46f, .03f, 0x11141f);
        disc(m, x - .26f * r, cy + .32f * r, r * .14f, z + .035f, S(0x88c0cc, M_PLAIN, .4f), 12);
      } else if (q[6] == "=") {
        m.st = S(partInk(q, 5, 0x1c1c1e), M_PLAIN, .6f);
        Rng r(seed + 5);
        for (float v = y + bh - .16f; v > y + .08f; v -= .17f) {
          const float e = bw * r.r(.24f, .4f);
          flatWall(m, x - e, x + e, v - .035f, v + .035f, z + .006f);
        }
      } else shopName(m, q[6].c_str(), (int)partNum(q, 7, (float)font), x, y + bh * .5f, z + .03f, bw - .12f, bh * .72f, partInk(q, 5, 0x1c1c1e));
    }
    wallLamps(m, k, x0, w);
    if (k.has("crosspanel")) {  // Quantum, five panels above the fascia
      const float a = x0 + .44f * w, b = x0 + .96f * w;
      m.st = S(0x948265, M_STONE, .89f);
      m.bbox({a, 3.96f, 0}, {b, 4.59f, .09f}, 16);
      m.st = S(k.ink("crosspanel", 0xcbb995), M_STONE, .82f);
      for (float y : {3.96f, 4.59f}) m.box({(a + b) * .5f, y, .13f}, {(b - a) * .5f, .045f, .07f});
      for (int i = 0; i <= 5; i++) {
        const float x = lerp(a, b, i * .2f), e = x + (b - a) * .2f;
        m.box({x, 4.275f, .13f}, {.045f, .31f, .07f});
        if (i == 5) break;
        strut(m, {x, 3.98f, .12f}, {e, 4.57f, .12f}, .07f, .08f);
        strut(m, {x, 4.57f, .13f}, {e, 3.98f, .13f}, .07f, .08f);
      }
    }
    for (auto &q : partList(k.get("flag"))) {  // hangs from a pole that leans out
      const float x = x0 + partNum(q, 0, .5f) * w, y = partNum(q, 1, 3.6f), L = .95f;
      const vec3 A{x, y, .04f}, d = norm(vec3{0, .75f, 1}), B = A + d * 1.35f;
      m.st = S(0xd8d4c8, M_METAL, .4f, 0, .4f);
      m.quad(A + vec3{-.02f, 0, 0}, A + vec3{.02f, 0, 0}, B + vec3{.02f, 0, 0}, B + vec3{-.02f, 0, 0}), m.quad(A + vec3{.02f, 0, 0}, A + vec3{-.02f, 0, 0}, B + vec3{-.02f, 0, 0}, B + vec3{.02f, 0, 0});
      for (int i = 0; i < 3; i++) {
        m.st = S(i == 1 ? 0xf2f0ea : 0xc8242c, M_CLOTH, .9f);
        const float t0 = i ? i == 1 ? .25f : .75f : 0, t1 = i ? i == 1 ? .75f : 1 : .25f;
        const vec3 p = B - d * (t0 * L), r = B - d * (t1 * L), h{.12f, -.62f, 0};
        m.quad(p + h, r + h, r, p), m.quad(r + h, p + h, p, r);
      }
      m.st = S(0xc8242c, M_CLOTH, .9f);
      const vec3 c = B - d * (.5f * L) + vec3{.06f, -.31f, 0};
      for (float s : {-1.f, 1.f}) {
        const vec3 o{s * .012f, 0, 0}, u = d * .13f, v{0, .17f, 0};
        s > 0 ? m.quad(c + o - v, c + o - u, c + o + v, c + o + u) : m.quad(c + o - v, c + o + u, c + o + v, c + o - u);
      }
    }
    for (auto &q : partList(k.get("carts"))) {
      const float x = x0 + partNum(q, 0, .2f) * w;
      const Finish rail = S(partInk(q, 1, 0xb42830), M_METAL, .5f);
      for (float a : {x - .55f, x + .51f})
        for (float z : {.26f, .74f}) {
          m.st = S(0x242426, M_PLAIN, .8f);
          m.bbox({a - .02f, 0, z - .03f}, {a + .06f, .12f, z + .07f}, 4);
          m.st = rail;
          m.bbox({a, .12f, z}, {a + .04f, .88f, z + .04f}, 0);
        }
      Rng r(seed + (uint32_t)((x - x0) * 100));
      static const unsigned covers[] = {0x795447, 0x345479, 0xe4c98e, 0xc85438, 0x345848, 0xe4ded0};
      for (float y : {.13f, .66f}) {
        m.st = rail;
        m.bbox({x - .57f, y, .24f}, {x + .57f, y + .08f, .8f}, 0);
        for (float a = x - .48f; a < x + .44f;) {
          const float t = r.r(.035f, .08f), h = r.r(.25f, .34f);
          m.st = S(covers[r.i(6)], M_PLAIN, .8f);
          m.bbox({a, y + .08f, .47f}, {a + t, y + h, .72f}, 4);
          a += t + .005f;
        }
      }
      hold(m, {x - .57f, 0, .24f}, {x + .57f, .88f, .8f}, SF_METAL);
    }
    for (auto &q : partList(k.get("tubs"))) {
      const float x = x0 + partNum(q, 0, .1f) * w, z = .5f;
      m.st = S(partInk(q, 1, 0x3a3c40), M_PLAIN, .8f);
      m.bbox({x - .27f, 0, z - .27f}, {x + .27f, .56f, z + .27f}, 4);
      // These are seen from a few steps away. Use the sprigs from a porch
      // pot instead of crossing whole tree crowns at eye level.
      Rng plant(seed + (uint32_t)fabsf(101.f * x));
      m.st = S(0x3b2e22, M_PLAIN, .95f);
      m.box({x, .56f, z}, {.24f, .008f, .24f});
      leaves(m, {x, .56f, z}, .46f, false, plant);
      for (float a : {-.13f, .13f}) leaves(m, {x + a, .56f, z + .1f}, .31f, false, plant);
      if (q.size() > 2) {
        m.st = S(partInk(q, 2, 0xd84a5a), M_PLAIN, .8f);
        for (int i = 0; i < 6; i++) m.box({x - .25f + i * .1f, .82f + .07f * (i * 5 % 3), z + .22f + .03f * (i % 2)}, {.035f, .035f, .02f}, 16);
      }
      hold(m, {x - .27f, 0, z - .27f}, {x + .27f, .6f, z + .27f}, SF_BRICK);
    }
    std::vector<const Bay_ *> open;
    for (auto &q : bay)
      if (q.open()) open.push_back(&q);
    if (const std::string f = k.get("fold"); !f.empty()) {
      const auto list = partList(f);
      m.st = S(k.ink("foldc", 0xb4b6b8), M_METAL, .45f, 0, .5f);
      for (size_t i = 0; i < open.size(); i++) {
        if (f != "all" && std::none_of(list.begin(), list.end(), [&](auto &q) { return atoi(q[0].c_str()) == (int)i; })) continue;
        const float a = open[i]->a + .03f, A = open[i]->b - .03f, b = a + (A - a) * .13f, z = -.03f, t = .018f, lo = .06f, hi = H - .08f, u = .62f;  // u: height of one diamond
        const int n = std::max(2, (int)roundf((A - a) / .36f)), r = std::max(2, (int)roundf((hi - lo) / u));
        const float p = (b - a) / n, v = (hi - lo) / r;
        for (int x = 0; x < n; x++)
          for (int y = 0; y < r; y++) {
            const float X = a + x * p, Y = lo + y * v;
            m.quad({X - t, Y, z}, {X + t, Y, z}, {X + p + t, Y + v, z}, {X + p - t, Y + v, z}), m.quad({X + p - t, Y, z + .004f}, {X + p + t, Y, z + .004f}, {X + t, Y + v, z + .004f}, {X - t, Y + v, z + .004f});
          }
        for (float x : {a, b}) m.bbox({x - .025f, 0, z - .02f}, {x + .025f, H, z + .02f}, 16 | 12);
      }
    }
    const float deck = k.own ? k.num("deck", 0) : 0;
    const auto slab = [&](vec3 a, vec3 b) {
      m.st = S(0x736e66, M_STONE, .9f);
      m.bbox(a, b, 4);
      hold(m, a, b, SF_BRICK, false);
    };
    if (deck > 0)
      for (auto &q : bay)
        if (q.k == 'd' || q.k == 't') {
          const int n = std::max(1, (int)ceilf(deck / .17f));
          for (int i = 0; i < n; i++)
            slab({q.a - .12f, -deck, i ? .65f + (i - 1) * .32f : -.03f}, {q.b + .12f, -i * deck / n, .65f + i * .32f});
        }
    for (auto &q : partList(k.get("patio"))) {
      const float a = x0 + partNum(q, 0, 0) * w, b = x0 + partNum(q, 1, 1) * w, d = std::min(2.f, partNum(q, 2, 1.5f));
      if (deck > 0) slab({a - .04f, -deck, 0}, {b + .04f, 0, d + .05f});
      m.st = S(partInk(q, 3, 0x1c1d1f), M_METAL, .55f, 0, .3f);
      const auto side = [&](vec3 p, vec3 r) {
        const float L = len(r - p);
        const vec3 e = (r - p) * (1 / L), o = vec3{e.z, 0, -e.x} * .02f;
        for (float y : {.12f, .98f}) m.quad(p + o * -1 + vec3{0, y, 0}, r + o * -1 + vec3{0, y, 0}, r + o * -1 + vec3{0, y + .05f, 0}, p + o * -1 + vec3{0, y + .05f, 0}), m.quad(r + o + vec3{0, y, 0}, p + o + vec3{0, y, 0}, p + o + vec3{0, y + .05f, 0}, r + o + vec3{0, y + .05f, 0});
        for (int i = 0, n = std::max(2, (int)(L / .17f)); i <= n; i++) {
          const vec3 c = lerp(p, r, (float)i / n);
          const float t = i % 9 && i < n ? .011f : .028f;
          m.bbox({c.x - t, 0, c.z - t}, {c.x + t, 1.02f, c.z + t}, 12);
        }
      };
      side({a, 0, d}, {b, 0, d}), side({a, 0, .1f}, {a, 0, d}), side({b, 0, d}, {b, 0, .1f});
      hold(m, {a, 0, d - .04f}, {b, 1.02f, d + .04f}, SF_METAL), hold(m, {a - .04f, 0, 0}, {a + .04f, 1.02f, d}, SF_METAL), hold(m, {b - .04f, 0, 0}, {b + .04f, 1.02f, d}, SF_METAL);
      if (k.has("roadhouse")) {
        const float mid = d * .5f;
        for (float x = a + 1.46f; x < b - 1; x += 2.91f) {
          m.st = S(0x27262a, M_METAL, .6f);
          m.box({x, .745f, mid}, {.39f, .026f, .39f});
          m.box({x, .36f, mid}, {.046f, .36f, .046f});
          m.box({x, .025f, mid}, {.26f, .025f, .26f});
          hold(m, {x - .39f, 0, mid - .39f}, {x + .39f, .77f, mid + .39f}, SF_METAL);
          wChair(m, {x - .69f, 0, mid}, .13f);
          wChair(m, {x + .69f, 0, mid}, PI - .2f);
        }
      }
      for (auto &p : partList(k.get("paras"))) {
        const float x = x0 + partNum(p, 0, .5f) * w, z = d * .52f, R = std::min(1.15f, d * .48f);
        m.st = S(0x6a5a48, M_WOOD, .7f);
        m.bbox({x - .025f, 0, z - .025f}, {x + .025f, 2.35f, z + .025f}, 12), m.bbox({x - .36f, .7f, z - .36f}, {x + .36f, .74f, z + .36f}, 0);
        m.st = S(partInk(p, 1, 0x2a4a34), M_CLOTH, .9f);
        for (int i = 0; i < 8; i++) {
          const float u = TAU * i / 8, v = TAU * (i + 1) / 8;
          const vec3 T{x, 2.62f, z}, A{x + R * cosf(u), 2.12f, z + R * sinf(u)}, B{x + R * cosf(v), 2.12f, z + R * sinf(v)};
          m.quad(B, A, T, T), m.quad(A, B, T, T);
        }
      }
    }
  }
