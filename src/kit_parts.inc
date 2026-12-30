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
    if (k.has("sumner") && win.size() == 6 && w > 5) {
      // Two grated landings across the left pair of sashes at 392 Richmond.
      const float a = win[0].x - .75f, b = win[1].x + .78f, d = .74f;
      m.st = iron;
      for (int row : {0, 3}) {
        const float y = win[row].y - .16f, u = y + .96f;
        for (float z : {.08f, d}) {
          m.box({(a+b)*.5f, y, z}, {(b-a)*.5f, .045f, .038f});
          for (float x : {a, b}) m.box({x, y+.48f, z}, {.02f, .48f, .02f});
        }
        m.box({(a+b)*.5f, u, d}, {(b-a)*.5f, .021f, .023f});
        hold(m, {a, y-.052f, 0}, {b, y+.04f, d}, SF_METAL);
        for (int i = 0; i <= 4; ++i) {
          const float x = lerp(a, b, i*.25f);
          m.box({x, y, d*.5f}, {.032f, .044f, d*.5f});
          if (row) strut(m, {x, y-.55f, 0}, {x, y, d}, .044f, .044f);
          if (!i) continue;
          m.box({x, y+.48f, d}, {.017f, .48f, .017f});
          if (fine) for (float t : {y, u})
            strut(m, {x-(b-a)*.25f, t, d}, {x, t == y ? u : y, d}, .017f, .017f);
        }
        for (float x : {a, b}) m.box({x, u, d*.5f}, {.02f, .02f, d*.5f});
        if (fine) for (float x = a+.07f; x < b; x += .096f)
          m.box({x, y, d*.5f}, {.012f, .017f, d*.5f});
      }
      const float low = win[0].y + .8f, high = win[3].y - .16f;
      for (float x : {a, a+.44f}) m.box({x, (low+high)*.5f, d}, {.02f, (high-low)*.5f, .02f});
      for (float y = low+.27f; y < high; y += .29f) m.box({a+.22f, y, d}, {.22f, .015f, .015f});
      m.st = S(0xc3a07c, M_BRICK, .8f);
      for (float y : {top-1.04f, top-.46f})
        m.box({w*.5f, y, .046f}, {w*.325f, .045f, .028f});
      for (int i = 0; i <= 9; i++)
        m.box({w*(.175f+.65f*i/9), top-.75f, .046f}, {.027f, .29f, .028f});
    }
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
  // LeFood on Richmond. The three characters sit above their readings.
  static void leFood(MB m, float l, float y, float w, float h, float z, unsigned ink) {
    const float size = std::min(h * .335f, w * .106f);
    m.st = S(ink, M_PLAIN, .55f, .04f);
    // Square-ended pen in a 16 by 16 cell, measured down from the top.
    struct Stroke { float x, y, u, v; };
    auto write = [&](float cx, float cy, float width, float nib, std::initializer_list<Stroke> lines) {
      const float scale = width / 16, r = nib * scale * .5f;
      auto point = [&](float x, float t) { return vec3{cx + (x - 8) * scale, cy + (8 - t) * scale, z}; };
      for (Stroke a : lines) {
        vec3 p = point(a.x, a.y), q = point(a.u, a.v);
        const vec3 d = norm(q - p) * r, b{-d.y, d.x, 0};
        p = p - d;
        q = q + d;
        m.quad(p - b, q - b, q + b, p + b);
      }
    };
    const float x = l + .104f * w, step = .16f * w, c = y + h * .59f;
    write(x, c, size, 2.16f, { // 小
      {3,2,2,13},{2,13,1,13},{8,1,8,14.5f},{8,14.5f,5.7f,14.5f},{13,2,14,13},{14,13,15,13}});
    write(x + step, c, size, 1.58f, { // 粉
      {3.8f,1,3.8f,15},{1,1.5f,1.6f,4},{6.5f,1.5f,6,4},{1,6,6.5f,6},
      {3,7,1,14},{4.6f,8,6,12},{9.4f,3.7f,8.4f,6.6f},{9,1.5f,13.5f,1.5f},
      {13.5f,1.5f,15,6.6f},{8,8.8f,14.7f,8.8f},{14.7f,8.8f,14.7f,14.7f},
      {14.7f,14.7f,13,14.7f},{10.5f,9,8.6f,14.8f}});
    write(x + 2 * step, c, size, 1.6f, { // 馆
      {2.3f,1,1,5.4f},{2,2.8f,5.6f,2.8f},{5.6f,2.8f,5.1f,5},{2.8f,6,2.8f,14.8f},{2.8f,14.8f,5,14},
      {11,1,11.4f,2},{7,3.6f,7,2},{7,2,15,2},{15,2,15,3.6f},{7.8f,5,7.8f,15},
      {7.8f,5,14,5},{14,5,14,8.2f},{14,8.2f,8,8.2f},{8,11.3f,14.6f,11.3f},
      {14.6f,11.3f,14.6f,15},{14.6f,15,8,15}});
    for (float t : {.5f, 1.5f}) {
      const float u = x + t * step;
      flatWall(m, u - .009f, u + .009f, c - size * .55f, c + size * .55f, z);
    }
    // The small right-hand column reads 乐食 and 鲜食店.
    const float a = l + w * .856f, b = y + h * .49f, f = y + h * .202f, r = size * .407f;
    write(a - r * .56f, b, r, 1.15f, {
      {3,3,13,1},{3,3,2,7},{2,7,15,7},{8,4,8,15},{8,15,6,15},{4,10,1,14},{12,10,15,14}});
    for (vec2 p : {vec2{a + r * .56f,b},vec2{a,f}})
      write(p.x, p.y, r, 1.15f, {
        {1,5,8,1},{8,1,15,5},{8,3,8,5},{4,5,4,15},{4,15,8,14},{4,5,12,5},{4,7.5f,12,7.5f},
        {4,10,12,10},{12,5,12,10},{7,10,15,15},{11,12.6f,14,11}});
    write(a - r * 1.12f, f, r, 1.15f, {
      {3,1,1,4},{3,2,7,2},{7,2,5,5},{1.5f,5,7,5},{1.5f,5,1.5f,11.5f},{4.2f,5,4.2f,11.5f},
      {7,5,7,11.5f},{1.5f,8,7,8},{1.5f,11.5f,7,11.5f},{1,15,7,14},{10,1,11,3},{14,1,13,3},
      {9,4,15,4},{9,7.5f,15,7.5f},{9,11,15,11},{12,4,12,15}});
    write(a + r * 1.12f, f, r, 1.15f, {
      {8,1,9,3},{3,3,15,3},{3,3,3,10},{3,10,1,15},{9,5,9,10},{9,7,15,7},
      {5,10,14,10},{5,10,5,15},{14,10,14,15},{5,15,14,15}});
    for (float t : {.64f, .343f}) lozenge(m, a, y + t * h, .015f, .015f, z);
    m.st = S(0x733337, M_PLAIN, .62f);
    lozenge(m, l + .518f * w, y + .724f * h, size * .137f, size * .279f, z);
    const char *roman[] = {"XIAO", "FEN", "GUAN"};
    for (int i = 0; i < 3; ++i)
      shopName(m, roman[i], 8, x + step * i, y + h * .332f, z + .007f, size * .85f, h * .079f, ink, .04f, false);
    shopName(m, "LeFood", 8, a, y + h * .766f, z + .007f, w * .162f, h * .105f, ink, .04f, false);
  }

  // Richmond and Albert. Read the name around the corner, with the
  // red flower on the short face directly over the entrance.
  static void mexicanHouse(MB m, const std::vector<Bay_> &bay, float a, float w, float y, float h, bool side) {
    const float x = a + w * .5f;
    const Finish silver = S(0xc3bdaf, M_METAL, .51f), black = S(0x16161f, M_PLAIN, .62f);
    m.st = black;
    m.box({x, y, .073f}, {.5f * w + .031f, h * .5f, .101f});
    m.st = silver;
    for (float s : {-1.f, 1.f}) m.box({x, y + s * .5f * h, .09f}, {.5f * w + .045f, .029f, .108f});
    auto flower = [&](float u, float v, float r) {
      const Finish red = S(0xc32836, M_PLAIN, .67f, .045f);
      for (int j = 0; j < 8; j++) {
        const float t = TAU * j / 8;
        const vec3 dir{cosf(t), sinf(t), 0}, p{u, v, .189f}, q = p + dir * (r * .71f);
        m.st = red;
        strip(m, p, q, {0, 0, 1}, r * .34f);
        disc(m, q.x, q.y, r * .23f, .193f, red, 12);
      }
      disc(m, u, v, r * .263f, .201f, black);
      disc(m, u, v, r * .183f, .208f, S(0xf5b736, M_PLAIN, .64f));
    };
    // The little cactus and hat on the fascia and the projecting sign.
    auto crest = [&](MB o, float u, float v, float z, float r) {
      o.st = black;
      flatWall(o, u - 1.3f*r, u + 1.3f*r, v - r, v + r, z);
      o.st = S(0xd68e2c, M_PLAIN, .68f);
      flatWall(o, u - 1.1f*r, u + 1.1f*r, v - .87f*r, v - .27f*r, z + .005f);
      o.st = S(0x93ab46, M_PLAIN, .66f);
      for (int j = -1; j <= 1; ++j) {
        const float x1 = u + (j * .38f - .48f) * r, top = v + (j ? .27f : .71f) * r;
        flatWall(o, x1 - .133f*r, x1 + .133f*r, v - .26f*r, top, z + .01f);
        disc(o, x1, top, .133f*r, z + .014f, o.st, 8);
      }
      flatWall(o, u - .87f*r, u - .09f*r, v - .41f*r, v - .19f*r, z + .018f);
      const vec3 p{u + .49f*r, v + .03f*r, z + .023f}, d{.75f*r, -.34f*r, 0};
      o.st = S(0xffda88, M_PLAIN, .62f);
      strip(o, p - d, p + d, {0,0,1}, .23f*r);
      strip(o, p, p + vec3{.26f*r,.59f*r,0}, {0,0,1}, .67f*r);
      o.st = S(0xb53020, M_PLAIN, .63f);
      const vec3 q = p + vec3{.079f*r,.18f*r,.007f};
      strip(o, q - d*.45f, q + d*.45f, {0,0,1}, .148f*r);
    };
    if (!side) {
      flower(x, y, h * .445f);
      // A narrow, two-column sign over the corner, readable from both streets.
      const float bx = a + w - .28f;
      m.st = black;
      for (float t : {4.13f, 5.82f}) m.box({bx, t, .22f}, {.043f, .042f, .24f});
      m.st = S(0x8b2525, M_METAL, .57f);
      m.box({bx, 5.01f, .83f}, {.108f, 1.23f, .41f});
      m.box({bx, 6.44f, .83f}, {.131f, .233f, .65f});
      for (float s : {-1.f, 1.f}) {
        MB o = acrossWall(m, bx, 5.01f, s, false);
        const float u = -s * .83f;
        o.st = black;
        flatWall(o, u - .336f, u + .336f, -1.17f, 1.17f, .118f);
        for (int j = 0; j < 7; ++j) {
          const float t = (3 - j) * .306f;
          const char left[] = {"MEXICAN"[j], 0};
          shopName(o, left, 10, u - .15f, t, .126f, .235f, .251f, j == 3 ? 0x9eb646 : 0xfff4dc);
          if (j == 0 || j == 6) disc(o, u + .15f, t, .076f, .129f, S(0xda3838, M_PLAIN, .64f));
          else {
            const char right[] = {"HOUSE"[j - 1], 0};
            shopName(o, right, 10, u + .15f, t, .126f, .235f, .251f, j == 2 ? 0xf3b449 : 0xfff4dc);
          }
        }
        crest(o, u, 1.43f, .14f, .21f);
      }
      for (const auto &b : bay) if (b.k == 'd') {
        m.st = S(0xd85d22, M_PLAIN, .7f);
        for (float d : {-1.f, 1.f}) m.box({x + d * (b.b - b.a) * .5f, 1.19f, -.16f}, {.042f, 1.19f, .19f});
        shopName(m, "565", 8, x, 2.44f, .055f, .34f, .12f, 0xf1e9dc, .03f);
      }
      return;
    }
    const bool albert = w > 7;
    const float u = albert ? a + w - 2.58f : a + 1.91f;
    shopName(m, albert ? "MEXICAN" : "HOUSE", 10, u, y, .196f, albert ? 4.72f : 3.47f, h * .75f, 0xf6efe5, .065f, false);
    crest(m, albert ? a + w - 5.58f : a + w - .71f, y, .186f, .344f);
    for (const auto &b : bay) if (b.k == 'w') {
      const float v = .5f * (b.a + b.b), r = .5f * (b.b - b.a);
      m.st = silver;
      for (float s : {-1.f, 1.f}) {
        m.box({v + s * (r + .042f), 1.555f, .027f}, {.047f, .9f, .048f});
        m.box({v, 1.555f + s * .86f, .028f}, {r + .095f, .044f, .05f});
      }
      // Food boards between the windows and entrance. Draw the colours
      // of the printed plates, then the names and the petals on the glass.
      const char *word = albert ? "BURROS" : "TACOS";
      const float p = albert ? (b.b + a + w) * .5f : (a + b.a) * .5f;
      const Finish maize = S(0xf2aa2a, M_PLAIN, .73f), tomato = S(0xaf3222, M_PLAIN, .77f),
                   leaf = S(0x74962f, M_PLAIN, .75f), paper = S(0xffdf9e, M_PLAIN, .72f);
      if ((albert ? a + w - b.b : b.a - a) > 1.16f) {
        m.st = silver;
        m.box({p, 1.63f, .034f}, {.519f, .708f, .047f});
        m.st = maize;
        flatWall(m, p - .478f, p + .478f, .96f, 2.30f, .09f);
        disc(m, p, 1.44f, .454f, .098f, paper, 24);
        for (int j = 0; j < 3; ++j) {
          const float c = p + (j - 1) * .235f;
          const vec3 d{.087f, -.045f, 0}, a0{c - .118f, 1.61f, .105f}, b0{c + .094f, 1.22f, .105f};
          m.st = j == 1 ? tomato : S(0x8a4225, M_PLAIN, .82f);
          strip(m, a0, b0, {0, 0, 1}, .176f);
          m.st = maize;
          strip(m, a0 + d, b0 + d, {0, 0, 1}, .042f);
          for (int k = 0; k < 6; ++k) {
            const vec3 q = a0 + (b0 - a0) * (k * .18f) - d * (k % 2 ? .75f : .32f);
            disc(m, q.x, q.y, .042f, .114f, k % 3 ? leaf : tomato, 6);
          }
        }
        m.st = tomato;
        flatWall(m, p - .478f, p + .478f, 1.91f, 2.19f, .105f);
        shopName(m, word, 2, p, 2.05f, .114f, .8f, .206f, 0xffefca);
      }
      shopName(m, word, 10, v, 1.022f, .02f, r * 1.23f, .37f, 0xffefe3, .05f, false);
      for (float d : {-1.f, 1.f}) {
        const vec3 o{v + d * r * .705f, .904f, .033f};
        for (int j = 0; j < 3; ++j) {
          const float t = .25f + .55f * j;
          const vec3 q = o + vec3{d * cosf(t), sinf(t), 0} * .213f;
          m.st = albert && j == 1 ? tomato : maize;
          strip(m, o, q, {0, 0, 1}, .062f);
          disc(m, q.x, q.y, .057f, .041f, m.st, 9);
        }
      }
      m.st = black;
      m.box({v, 1.32f, .082f}, {r, .016f, .019f});
      for (int i = 0; i < 7; ++i) {
        const float p = v + (i - 3) * .28f * r;
        m.cyl({p, .749f, .082f}, {p, 1.36f, .082f}, .009f, .009f, 5);
        m.ball({p, 1.365f, .082f}, {.039f, .039f, .039f}, 6, 4);
      }
    }
  }
  // Hamilton Road. The pink vinyl continues from the glass door onto
  // the panes either side. Leave the centre of the ring transparent.
  static void balbonis(MB m, const std::vector<Bay_> &bay, float H, float cx, float width, float cy, float height) {
    const Finish metal = S(0x989da1, M_METAL, .44f);
    const float x = (bay[1].a + bay[1].b) * .5f;
    m.st = metal;
    for (float z : {.08f, .83f}) {
      for (float y : {H + .14f, H + .26f})
        m.box({cx, y, z}, {width * .561f, .032f, .028f});
    }
    for (int i = -14; i <= 14; ++i)
      m.box({cx + width * .0398f * i, H + .19f, .45f}, {.025f, .033f, .437f});
    // Light blue board, white script and tall dark capitals.
    m.st = S(0x7ebebd, M_PLAIN, .62f);
    m.box({cx, cy, .137f}, {width * .5f, height * .5f, .092f});
    // Fit the painted swashes, including the ascenders and the shadow.
    const Type &script = tType[5];
    const vec2 bounds = inkOf(script, "Balboni's");
    const float size = std::min(.526f * width / std::max(.1f, typeW(script, "Balboni's", 1)),
                                .73f * height / std::max(.1f, bounds.y - bounds.x));
    if (written) signOf = "Balboni's", signNo++;
    for (int i : {0, 1})
      typeSet(m, script, "Balboni's", cx - .157f * width + .015f * i, cy - size * .5f * (bounds.x + bounds.y) - .014f + .028f * i,
              .24f + .016f * i, size, i ? 0xfaf9f5 : 0x364853, .05f);
    shopName(m, "DONUT SHOP", 2, cx + .235f * width, cy - .021f, .245f, width * .373f, .49f * height, 0x242330, .04f, false);
    for (int i : {0, 2}) {
      const float a = bay[i].a, b = bay[i].b;
      m.st = S(0x595958, M_STONE, .91f);
      flatWall(m, a, b, -.11f, .6f, .017f);
      m.st = S(0xc8cbcd, M_STONE, .9f);
      for (int j = 0; j < 3; ++j)
        for (float l = a - (j % 2) * .228f; l < b - .01f; l += .456f)
          flatWall(m, std::max(a, l) + .005f, std::min(b, l + .456f) - .005f, .2f * j, .2f * j + .19f, .024f);
      m.st = S(0x24252a, M_METAL, .54f);
      m.box({.5f * (a + b), .622f, .035f}, {.5f * (b - a), .039f, .055f});
    }
    const auto point = [&](float angle, float r, float z) { return vec3{x + r * cosf(angle), 1.32f + r * sinf(angle), z}; };
    const auto band = [&](float inner, float outer, float z, unsigned colour) {
      m.st = S(colour, M_PLAIN, .49f);
      for (int i = 0; i < 48; ++i) {
        const float a = TAU * i / 48, b = TAU * (i + 1) / 48;
        m.quad(point(a, inner, z), point(a, outer, z), point(b, outer, z), point(b, inner, z));
      }
    };
    Rng rng(549);
    const Finish icing = S(0xcc6092, M_PLAIN, .41f);
    for (int i = 0; i < 27; ++i) {
      const float a = TAU * i / 27, r = rng.r(.85f, 1.17f);
      const vec3 tip = point(a, r, .036f);
      m.st = icing;
      m.quad(point(a - .18f, .624f, .036f), tip, tip, point(a + .18f, .624f, .036f));
      disc(m, tip.x, tip.y, .019f, tip.z, icing, 8);
    }
    band(.158f, .821f, .043f, 0xc75a8a);
    band(.164f, .708f, .048f, 0xa95336);
    band(.173f, .691f, .051f, 0xe9a775);
    band(.187f, .667f, .055f, 0xe678a3);
    band(.252f, .617f, .059f, 0xf094b6);
    const unsigned sugar[] = {0x43afbe, 0x954673, 0xffefb1, 0xffdbdb, 0x609f81, 0xa96642};
    for (int i = 0; i < 90; ++i) {
      const vec3 c = point(i * 2.4f, .29f + .0035f * i, .065f);
      const float a = rng.r(0, PI);
      const vec3 d{.042f * cosf(a), .042f * sinf(a), 0};
      m.st = S(sugar[rng.i(6)], M_PLAIN, .48f);
      strip(m, c - d, c + d, {0, 0, 1}, .023f);
    }
    // The pull stands proud of the printed glass.
    m.st = S(0x262325, M_METAL, .42f);
    const float pull = bay[1].a + .13f;
    for (float y : {.97f, 1.18f}) m.cyl({pull, y, .064f}, {pull, y, .15f}, .018f, .018f, 8);
    m.cyl({pull, .96f, .15f}, {pull, 1.19f, .15f}, .018f, .018f, 8);
  }
  // Unit 1, 208 Piccadilly. The name is on a small square beside
  // the door, below a caged lamp. The long stroke of the R underlines it.
  void reverie(MB m, const Bay_ &door, float H) {
    const float x = door.a - .715f, y = 1.586f;
    const Finish iron = S(0x1f2529, M_METAL, .64f), red = S(0x6e3535, M_WOOD, .83f);
    m.st = red;
    for (float u : {door.a, door.b}) m.box({u, H * .5f, .047f}, {.076f, H * .5f, .064f});
    m.box({(door.a + door.b) * .5f, H + .106f, .045f}, {(door.b - door.a) * .5f + .166f, .106f, .08f});
    m.st = S(0xf7f7f3, M_PLAIN, .74f);
    m.box({x, y, .041f}, {.418f, .416f, .028f});
    m.st = iron;
    const auto stroke = [&](vec2 a, vec2 b, vec2 c, float w) {
      vec3 prev{x + a.x, y + a.y, .082f};
      for (int i = 1; i <= 12; ++i) {
        const float t = i / 12.f, s = 1 - t;
        const vec2 p = a * (s * s) + b * (2 * s * t) + c * (t * t);
        const vec3 next{x + p.x, y + p.y, .082f};
        strip(m, prev, next, {0, 0, 1}, w);
        prev = next;
      }
    };
    stroke({-.351f, .056f}, {-.185f, .172f}, {.048f, .096f}, .023f);
    stroke({.048f, .096f}, {.275f, -.012f}, {-.327f, -.125f}, .018f);
    stroke({-.187f, .067f}, {-.224f, -.054f}, {-.211f, -.263f}, .018f);
    stroke({-.327f, -.105f}, {-.112f, -.253f}, {.158f, -.267f}, .021f);
    shopName(m, "everie", 4, x + .148f, y - .156f, .087f, .42f, .161f, 0x20262b, .016f, false);
    m.st = iron;
    m.box({x, 2.74f, .068f}, {.018f, .254f, .023f});
    m.box({x, 2.528f, .134f}, {.033f, .035f, .11f});
    m.ball({x, 2.446f, .21f}, {.162f, .111f, .162f}, 12, 5);
    m.st = S(0xf6e2b2, M_PLAIN, .43f, .33f);
    m.ball({x, 2.345f, .21f}, {.061f, .088f, .061f}, 10, 6);
    m.st = iron;
    for (float dx : {-.062f, 0.f, .062f}) m.box({x + dx, 2.333f, .284f}, {.005f, .088f, .006f});
    for (float h : {2.262f, 2.315f}) m.box({x, h, .284f}, {.071f, .005f, .006f});
    // A low box with trailing stems and pink flowers.
    m.st = red;
    m.box({x - .26f, .694f, .238f}, {.813f, .26f, .212f});
    m.box({x - .26f, .923f, .233f}, {.852f, .051f, .24f});
    Rng rng(208);
    for (int i = 0; i < 11; ++i) {
      const float u = x - .989f + .146f * i;
      leaves(m, {u, .956f, .294f}, rng.r(.165f, .254f), false, rng);
      for (int j = 0; j < 3; ++j) {
        const vec3 c{u + rng.r(-.06f,.06f), rng.r(.918f,1.13f), rng.r(.445f,.532f)};
        m.st = S((i + j) % 4 ? 0xcd2554 : 0xf2b2b9, M_PLAIN, .63f);
        for (int k = 0; k < 5; ++k)
          m.ball(c + vec3{.029f * cosf(k * TAU / 5), .029f * sinf(k * TAU / 5), 0}, {.022f,.024f,.017f}, 5, 3);
      }
    }
  }
  // The Singing Chef, Fanshawe Park Road. The same bird sings in the
  // two transoms and stands beside the name high over the double doors.
  static void singingChef(MB m, const std::vector<Bay_> &bay, float H, float cy) {
    const unsigned dark = 0x241d22, egg = 0xffd31c, white = 0xfffbee;
    const Finish ink = S(dark, M_PLAIN, .61f), paper = S(white, M_PLAIN, .62f, .06f), gold = S(egg, M_PLAIN, .52f, .08f);
    const auto bird = [&](float x, float y, float r, float z) {
      const auto point = [&](float a, float b, float d) { return vec3{x + a * r, y + b * r, z + d}; };
      const auto spot = [&](float a, float b, float radius, float d, Finish f) {
        disc(m, x + a * r, y + b * r, radius * r, z + d, f, 18);
      };
      for (float t : {.054f, 0.f}) {
        const float d = t ? 0 : .012f;
        m.st = t ? ink : paper;
        m.quad(point(-.31f, .11f, d), point(.16f, .36f, d), point(-.13f, .84f + t, d), point(-.65f - t, .63f, d));
        for (vec2 p : {vec2{-.51f, .66f}, vec2{-.325f, .81f}, vec2{-.144f, .78f}})
          spot(p.x, p.y, .197f + t, d + .002f, t ? ink : paper);
        spot(.013f, .115f, .4f + t, d + .004f, t ? ink : gold);
        m.st = t ? ink : gold;
        m.quad(point(-.475f - t, -.24f, d + .006f), point(.026f, -.51f - t, d + .006f),
               point(.48f + t, -.414f, d + .006f), point(.38f + t, .19f, d + .006f));
        for (float a : {-.05f, .19f}) {
          const vec3 tip = point(.59f + t * 1.65f, a + .015f, d + .008f);
          m.quad(point(.29f, a - .15f - t, d + .008f), tip, tip, point(.29f, a + .106f + t, d + .008f));
        }
        m.st = t ? ink : paper;
        m.quad(point(-.62f - t, -.96f - t, d + .009f), point(.62f + t, -.96f - t, d + .009f),
               point(.48f + t, -.46f + t, d + .009f), point(-.48f - t, -.29f + t, d + .009f));
      }
      spot(.054f, .208f, .084f, .028f, ink);
      for (float a : {-.188f, .184f}) spot(a, -.763f, .038f, .028f, ink);
      m.st = ink;
      strut(m, point(-.39f, -.96f, .027f), point(-.31f, -.51f, .027f), .014f, .014f);
      strut(m, point(-.31f, -.51f, .027f), point(.48f, -.46f, .027f), .014f, .014f);
    };
    const float a = bay.front().a, b = bay.back().b;
    m.st = S(0xdabc89, M_PLAIN, .8f);
    m.box({(a + b) * .5f, 5.94f, .058f}, {(b - a) * .5f + .28f, .071f, .113f});
    for (int i : {0, 4}) {
      const float l = bay[i].a, h = bay[i ? 4 : 2].b, w = h - l, x = (l + h) * .5f;
      const float t = (2.24f + H) * .5f;
      m.st = ink;
      flatWall(m, l, h, 2.24f, H, .016f);
      bird(l + .151f * w, t, .57f, .026f);
      m.st = paper;
      for (int j = -2; j <= 2; ++j) {
        const auto staff = [&](float s) { return vec3{l + w * (.265f + s * .426f), t + .101f * j - .126f * cosf(s * PI), .038f}; };
        for (int k = 0; k < 12; ++k) {
          const vec3 p = staff(k / 12.f), q = staff((k + 1) / 12.f), u{0,.015f,0};
          m.quad(p, q, q + u, p + u);
        }
      }
      for (int j = 0; j < 3; ++j) {
        const float u = x + w * (.139f * j - .166f), v = t - .24f + .095f * j;
        disc(m, u, v, .087f, .044f, paper, 12);
        flatWall(m, u + .068f, u + .092f, v, v + .43f, .046f);
        strut(m, {u + .08f, v + .418f, .045f}, {u + .21f, v + .27f, .045f}, .026f, .021f);
      }
      shopName(m, "FOOD SO GOOD", 2, l + .846f * w, t + .206f, .04f, w * .242f, .177f, white, .06f, false);
      shopName(m, "IT WILL MAKE", 2, l + .846f * w, t, .04f, w * .242f, .177f, egg, .06f, false);
      shopName(m, "YOU SING.", 2, l + .846f * w, t - .243f, .04f, w * .242f, .24f, white, .06f, false);
      m.st = S(0xe4d7bb, M_METAL, .5f);
      // The last post sits between the stave and the first letter of FOOD.
      for (float u : {0.f, .25f, .549f, .708f, 1.f}) m.box({l + u * w, t, .086f}, {.023f, t - 2.22f, .022f});
      m.box({x, 2.24f, .048f}, {.5f * w, .04f, .053f});
      const auto arch = [&](int j, float y) { return vec3{l + j * w / 18, H + y + .244f * sinf(j * PI / 18), .113f}; };
      for (int j = 0; j < 18; ++j) {
        m.st = ink;
        m.quad({arch(j, 0).x, H, .113f}, {arch(j + 1, 0).x, H, .113f}, arch(j + 1, 0), arch(j, 0));
        m.st = S(0xe6c58d, M_PLAIN, .78f);
        m.quad(arch(j, 0), arch(j + 1, 0), arch(j + 1, .112f), arch(j, .112f));
      }
      if (i == 0) {
        bird(x + .94f, cy, .784f, .064f);
        const auto label = [&](const char *name, float y, float height, int font, unsigned col) {
          for (float offset : {-.033f, .033f, 0.f})
            shopName(m, name, font, x - .551f + offset, y - fabsf(offset), offset ? .06f : .088f, 1.98f, height, offset ? dark : col, .06f, false);
        };
        label("THE", cy + .62f, .305f, 2, white);
        label("SINGING", cy + .21f, .398f, 1, egg);
        label("CHEF", cy - .395f, .674f, 2, white);
      } else {
        shopName(m, "BREAKFAST & LUNCH", 0, x, cy + .18f, .049f, w * .79f, .32f, dark, 0, false);
        shopName(m, "RESTAURANT", 0, x, cy - .21f, .049f, w * .66f, .312f, dark, 0, false);
      }
    }
    const float c = (bay[3].a + bay[3].b) * .5f;
    m.st = S(0xb29473, M_PLAIN, .83f);
    m.box({c, 3.21f, .085f}, {.46f, 2.68f, .108f});
    m.st = S(0xc4ac86, M_BRICK, .89f, 0, 1);
    m.box({c, .992f, .111f}, {.479f, 1.078f, .122f});
    m.st = S(0xe7c892, M_PLAIN, .76f);
    m.box({c, 2.065f, .14f}, {.52f, .077f, .144f});
    m.box({c, 3.9f, .241f}, {.23f, .095f, .13f});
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
    if (deck > 0 && !k.has("sagi"))  // Sagi has steps at the outer edge of the veranda.
      for (auto &q : bay)
        if (q.k == 'd' || q.k == 't') {
          const int n = std::max(1, (int)ceilf(deck / .17f));
          for (int i = 0; i < n; i++)
            slab({q.a - .12f, -deck, i ? .65f + (i - 1) * .32f : -.03f}, {q.b + .12f, -i * deck / n, .65f + i * .32f});
        }
    const bool taverna = k.has("taverna");
    const float stepX = x0 + .516f * w, upper = .367f, lower = .205f;
    if (taverna) {
      m.st = S(0xaba69c, M_SIDEWALK, .86f);
      // The grade rises about 35 cm along the side. Step the paving
      // between umbrella pairs so each table stands on a level landing.
      const auto terrace = [&](float a, float b, float top) {
        const vec3 lo{a, -.26f, 0}, hi{b, top, 3.03f};
        m.bbox(lo, hi, 20);
        hold(m, lo, hi, SF_CONCRETE, false);
      };
      terrace(x0 + .195f * w, stepX, upper);
      terrace(stepX, x0 + .823f * w, lower);
      terrace(x0 + .823f * w, x0 + w + 2.7f, .107f);
      // Potted evergreens between the end of the patio and the corner.
      Rng rng(seed);
      for (int i = 0; i < 5; ++i) {
        const float x = x0 + w - .43f - .71f * i, z = 1.67f, h = rng.r(1.55f, 2.1f);
        m.st = S(0x343538, M_PLAIN, .82f);
        m.box({x, .21f, z}, {.28f, .27f, .28f});
        hold(m, {x - .28f, -.06f, z - .28f}, {x + .28f, .58f, z + .28f}, SF_BRICK);
        for (int j = 0; j < 10; ++j) {
          const float t = j * .1f, radius = .44f - .27f * t;
          leaves(m, {x, .46f + t * h, z}, radius, false, rng);
        }
      }
    }
    for (auto &q : partList(k.get("patio"))) {
      const float a = x0 + partNum(q, 0, 0) * w, b = x0 + partNum(q, 1, 1) * w, d = std::min(2.f, partNum(q, 2, 1.5f));
      if (deck > 0) slab({a - .04f, -deck, 0}, {b + .04f, 0, d + .05f});
      m.st = S(partInk(q, 3, 0x1c1d1f), M_METAL, .55f, 0, .3f);
      const float base = taverna ? lower : 0.f;
      const auto side = [&](vec3 p, vec3 r) {
        const float L = len(r - p);
        const vec3 e = (r - p) * (1 / L), o = vec3{e.z, 0, -e.x} * .02f;
        for (float y : {base + .12f, base + .98f}) m.quad(p + o * -1 + vec3{0, y, 0}, r + o * -1 + vec3{0, y, 0}, r + o * -1 + vec3{0, y + .05f, 0}, p + o * -1 + vec3{0, y + .05f, 0}), m.quad(r + o + vec3{0, y, 0}, p + o + vec3{0, y, 0}, p + o + vec3{0, y + .05f, 0}, r + o + vec3{0, y + .05f, 0});
        for (int i = 0, n = std::max(2, (int)(L / .17f)); i <= n; i++) {
          const vec3 c = lerp(p, r, (float)i / n);
          const float t = i % 9 && i < n ? .011f : .028f;
          m.bbox({c.x - t, 0, c.z - t}, {c.x + t, base + 1.02f, c.z + t}, 12);
        }
      };
      side({a, 0, d}, {b, 0, d}), side({a, 0, .1f}, {a, 0, d}), side({b, 0, d}, {b, 0, .1f});
      hold(m, {a, 0, d - .04f}, {b, base + 1.02f, d + .04f}, SF_METAL), hold(m, {a - .04f, 0, 0}, {a + .04f, base + 1.02f, d}, SF_METAL), hold(m, {b - .04f, 0, 0}, {b + .04f, base + 1.02f, d}, SF_METAL);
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
        const float y = taverna ? (x < stepX ? upper : lower) : 0;
        if (y > 0) {
          wChair(m, {x - .68f, y, z}, .12f);
          wChair(m, {x + .68f, y, z}, PI - .13f);
          hold(m, {x - .36f, y, z - .36f}, {x + .36f, y + .74f, z + .36f}, SF_WOOD);
        }
        m.st = S(0x6a5a48, M_WOOD, .7f);
        m.bbox({x - .025f, y, z - .025f}, {x + .025f, y + 2.35f, z + .025f}, 12), m.bbox({x - .36f, y + .7f, z - .36f}, {x + .36f, y + .74f, z + .36f}, 0);
        m.st = S(partInk(p, 1, 0x2a4a34), M_CLOTH, .9f);
        for (int i = 0; i < 8; i++) {
          const float u = TAU * i / 8, v = TAU * (i + 1) / 8;
          const vec3 T{x, y + 2.62f, z}, A{x + R * cosf(u), y + 2.12f, z + R * sinf(u)}, B{x + R * cosf(v), y + 2.12f, z + R * sinf(v)};
          m.quad(B, A, T, T), m.quad(A, B, T, T);
        }
      }
    }
  }
