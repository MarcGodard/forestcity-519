  // ---- one real shop front over its shop, as tools/cities/<name>.json has it under "fronts" by the name on the board ----
  // wall mat    colour, brick (usual) painted stone plain metal           rows  from the first floor up, "kind:how many", kinds flat seg arch wide none; "seg:4,arch:2-2": in groups; "0": one floor
  // h G         height of the roof and of the ground floor, else 4.1 m and what the rows need; the bake cuts a house of that size and "w" out of the block
  // ww wh       width of a window in metres, its share of a floor  trim  colour round the windows    frame  of the sashes    sill
  // row         how high a floor may be, 3.9 m if it does not say: for the one tall window of a theatre
  // band pil    strips between floors, piers at both ends          cor   cornice, corn: flat bracket curve step gable mansard none; roof: of the mansard
  // up head     metres of wall over the roof, over the top row     panel  colour of a board over the top row
  // all          any value: the other walls on a street look the same
  // bg fg trim font awn base say   board, letters, woodwork, type, awning, ground floor, what is on the board        w  how wide it is, kept unless what is left beside it is too narrow for a shop
  // in          metres of bare wall beside the upper windows, for each row from below: "0,1.4"          dorm  how many dormers in the mansard
  // shut wawn   colour of shutters beside the upper windows, of awnings over them
  // The ground floor and the sign have keys of their own: kit_ground.inc. Ornament, stairs, flags and the like: kit_parts.inc
  void knownWindow(MB &m, const std::string &kind, float x, float y, float w, float h, const TownLook &k, int cell, bool fine) {
    const unsigned trim = k.ink("trim", 0xd8ccb4), frame = k.ink("frame", 0x2a2a2c);
    const bool arched = kind == "arch", seg = kind == "seg";
    const float a = x - w * .5f, b = x + w * .5f, up = y + h - (arched ? w * .5f : 0), rev = reveal(kind);
    if (fine) {
      sashWindow(m, {0, 0, x, y, w, h, arched}, frame, rev, cell, k.is("bars", "steel") ? 3 : kind == "wide" ? 4 : k.has("bars") ? atoi(k.get("bars")) : (cell >> 2) % 3 == 0 ? 1 : 0, kind != "wide" && !arched && cell % 17 == 3 ? h * .16f : 0);
      if (kind != "wide") windowGear(m, {0, 0, x, y, w, h, arched}, rev, (uint32_t)cell * 37u);
    } else if (arched) {
      arch(m, x, up - .01f, w, w * .5f + .01f, .09f, S(0x39464e, M_PLAIN, .12f), false, 6);
    }
    if (!fine) {
      m.st = S(0xffffff, M_WINDOW, .1f);
      const float u = cell * 3.1f + (3.1f - w) * .5f, v = 3.3f * (cell % 7) + .55f;
      m.quadUV({a, y, .09f}, {b, y, .09f}, {b, up, .09f}, {a, up, .09f}, {u, v, u + w, v + (up - y)});
    }
    if (k.has("shut") && !arched && kind != "wide") {
      m.st = S(k.ink("shut", 0), M_WOOD, .8f);
      const float t = std::min(.42f, w * .36f);
      for (float q : {a - t - .06f, b + .06f}) m.bbox({q, y, 0}, {q + t, up, fine ? .07f : .1f}, 16);
    }
    if (k.has("wawn")) {
      m.st = S(k.ink("wawn", 0), M_CLOTH, .9f);
      const float p = a - .15f, q = b + .15f, t = up + .15f, u_ = up - .5f, d = .75f;
      m.quad({q, u_, d}, {p, u_, d}, {p, t, .03f}, {q, t, .03f});
      for (int i = 0, n = fine && k.has("wstripe") ? std::max(4, (int)(w / .18f)) : 1; i < n; i++) {
        const float e = lerp(p, q, (float)i / n), g = lerp(p, q, (i + 1.f) / n);
        m.st = S(i & 1 ? k.ink("wstripe", 0) : k.ink("wawn", 0), M_CLOTH, .9f);
        m.quad({e, u_, d}, {g, u_, d}, {g, t, .03f}, {e, t, .03f});
      }
      m.st = S(k.ink("wawn", 0), M_CLOTH, .9f);
      m.quad({p, u_ - .14f, d}, {q, u_ - .14f, d}, {q, u_, d}, {p, u_, d});
    }
    if (!fine) return;
    m.st = S(trim, M_STONE, .8f, 0, .5f);
    m.bbox({a - .1f, y - .13f, -rev}, {b + .1f, y, .1f}, 16);  // sill
    if (seg) {                                               // a flat arch of bricks over it
      const float r = w * .5f + .16f;
      std::vector<vec2> o;
      for (int i = 0; i <= 6; i++) o.push_back({x - r + 2 * r * i / 6, up + .2f + .18f * sinf(PI * i / 6)});
      for (int i = 0; i < 6; i++) m.quad({o[i].x, up, .06f}, {o[i + 1].x, up, .06f}, {o[i + 1].x, o[i + 1].y, .06f}, {o[i].x, o[i].y, .06f});
    } else if (kind == "flat")
      m.bbox({a - .12f, up, 0}, {b + .12f, up + .24f, .05f}, 16);
    else if (arched)
      bow(m, x, up, w, w * .5f, .2f, .06f);
  }
  void knownFront(MB &m, const TownLook &k, float w, float G, float total, int seed, bool fine) {
    const Finish wall = townMat(k, k.ink("wall", 0xb8a884), "brick");
    const std::string corn = k.get("corn", "bracket");
    const unsigned cor = k.ink("cor", 0x3c3632);
    const float top = total + k.num("up", corn == "none" ? .5f : .9f), head = k.num("head", 0);
    m.st = wall;
    if (!fine) flatWall(m, 0, w, G, top, .02f);
    m.quad({w, total, -.3f}, {0, total, -.3f}, {0, top, -.3f}, {w, top, -.3f});
    m.quad({0, top, .02f}, {w, top, .02f}, {w, top, -.3f}, {0, top, -.3f});
    for (float s : {.02f, w - .02f}) m.quad({s, total, -.3f}, {s, total, .02f}, {s, top, .02f}, {s, top, -.3f}), m.quad({s, total, .02f}, {s, total, -.3f}, {s, top, -.3f}, {s, top, .02f});
    struct Row {
      std::string first;
      int second;
      std::vector<int> part;  // windows in each group
    };
    std::vector<Row> rows;
    for (const char *p = k.get("rows", "flat:3,flat:3"); *p;) {
      const char *c = strchr(p, ':'), *e = strchr(p, ',');
      if (!c || (e && c > e)) break;
      Row q{std::string(p, c), 0, {}};
      for (const char *d = c; d && (!e || d < e) && (*d == ':' || *d == '-'); d = strpbrk(d + 1, "-,")) q.part.push_back((int)clampf(atoi(d + 1), 1, 24)), q.second += q.part.back();
      rows.push_back(q);
      if (!e) break;
      p = e + 1;
    }
    std::vector<Pane_> win;
    const float dens = k.has("all") ? w / std::max(1.f, k.num("w", w)) : 1;
    const float pil = k.has("pil") ? .5f : 0, rim = pil + .25f, F = std::min(k.num("row", 3.9f), (total - head - G) / std::max<size_t>(1, rows.size()));  // lower than its neighbours: bare wall over it
    for (size_t r = 0; r < rows.size(); r++) {
      const std::string &kind = rows[r].first;
      const char *in = k.get("in", "0");
      for (size_t i = 0; i < r && strchr(in, ','); i++) in = strchr(in, ',') + 1;
      const float edge = rim + clampf((float)atof(in), 0, w * .35f);
      const int n = std::max(1, std::min((int)roundf(rows[r].second * (kind == "wide" ? 1 : dens)), (int)((w - 2 * edge) / 1.3f)));
      const auto &part = rows[r].part;
      const float gap = n == rows[r].second ? .8f : 0;  // between groups, in windows
      const float y = G + r * F, pitch = (w - 2 * edge) / (n + gap * (part.size() - 1)), wide = kind == "wide" ? pitch - .1f : std::min(k.num("ww", 1.15f), pitch - .35f), high = std::min(k.has("row") ? 6.f : 2.75f, F * k.num("wh", kind == "wide" ? .7f : .6f));
      if (r && k.has("band")) {
        m.st = S(k.ink("band", 0), M_STONE, .8f, 0, .5f);
        m.bbox({pil, y - .12f, 0}, {w - pil, y + .12f, .1f}, 16);
      }
      if (kind == "none" || wide < .3f) continue;
      for (int i = 0, g = 0, left = part[0]; i < n; i++, left--) {
        if (gap > 0 && !left) left = part[++g];
        win.push_back({(int)r, i, edge + (i + .5f + (gap > 0 ? g * gap : 0)) * pitch, y + (F - high) * .52f, wide, high, kind == "arch"});
        knownWindow(m, kind, edge + (i + .5f + (gap > 0 ? g * gap : 0)) * pitch, y + (F - high) * .52f, wide, high, k, (seed * 13 + (int)r * 31 + i) % 600, fine);
      }
    }
    if (fine) m.st = wall, piercedWall(m, 0, w, G, top, .02f, win, win.empty() ? 0 : win[0].w > 1.7f && !win[0].arch ? reveal("wide") : reveal("flat"), corn == "none" ? .55f : .4f);
    if (k.has("panel")) {
      const float y = total - std::max(head, .9f) + .1f, e = std::min(1.2f, w * .16f);
      m.st = S(k.ink("panel", 0), M_STONE, .8f, 0, .5f);
      m.bbox({e, y, 0}, {w - e, top - .55f, .08f}, 16);
    }
    if (pil > 0) {
      m.st = S(k.ink("pil", 0), k.is("mat", "stone") ? M_STONE : M_BRICK, .85f, 0, .5f);
      for (float x : {0.f, w - pil}) m.bbox({x + .02f, G, 0}, {x + pil - .02f, top - .3f, .14f}, 16 | 4);
    }
    frontParts(m, k, w, G, total, top, win, fine);
    if (fine) frontGear(m, w, G, total, top, win, (uint32_t)seed, wall.mat == M_BRICK);
    if (corn == "none") {
      m.st = S(cor, M_PLAIN, .7f);
      m.bbox({.03f, top, -.33f}, {w - .03f, top + .1f, .1f}, 0);
      if (fine) m.bbox({.03f, top - .09f, 0}, {w - .03f, top, .055f}, 16);  // its edge turned down
      return;
    }
    m.st = S(cor, M_PLAIN, .7f);
    if (corn == "mansard") {
      const float h = k.num("tall", 2.3f);
      m.bbox({.03f, top - .3f, 0}, {w - .03f, top, .4f}, 16);
      m.st = S(k.ink("roof", 0x3a3c40), M_PLAIN, .7f);
      m.quad({.03f, top, .3f}, {w - .03f, top, .3f}, {w - .03f, top + h, -.7f}, {.03f, top + h, -.7f});
      m.quad({w - .03f, total, -2}, {.03f, total, -2}, {.03f, top + h, -.7f}, {w - .03f, top + h, -.7f});
      for (float s : {.03f, w - .03f}) m.quad({s, total, .3f}, {s, total, -2}, {s, top + h, -.7f}, {s, top + h, -.71f}), m.quad({s, total, -2}, {s, total, .3f}, {s, top + h, -.71f}, {s, top + h, -.7f});
      const int dorm = h > 1.7f ? atoi(k.get("dorm", "0")) : 0;
      const float e = std::min(.62f, w / std::max(1, dorm) * .36f), y0 = top + .3f, y1 = top + h * .74f;
      for (int i = 0; i < dorm; i++) {  // little houses in the slope, a window in each
        const float x = w * (i + .5f) / dorm;
        m.st = S(k.ink("cor", 0x3c3632), M_PLAIN, .7f);
        m.bbox({x - e, y0, -.65f}, {x + e, y1, .26f}, 0);
        m.bbox({x - e - .1f, y1, -.65f}, {x + e + .1f, y1 + .14f, .36f}, 0);
        m.st = S(0xffffff, M_WINDOW, .1f);
        const float a = x - e + .14f, b = x + e - .14f, u = ((seed * 7 + i) % 600) * 3.1f + .9f;
        m.quadUV({a, y0 + .12f, .27f}, {b, y0 + .12f, .27f}, {b, y1 - .1f, .27f}, {a, y1 - .1f, .27f}, {u, .4f, u + b - a, .4f + y1 - y0 - .22f});
      }
      return;
    }
    const float d = corn == "flat" ? .3f : .5f;
    if (corn == "curve" || corn == "step") {  // the wall goes on in the middle, under a bow or a square head
      const float r = corn == "curve" ? w * .5f - pil : w * .22f, h = k.num("tall", corn == "curve" ? 1.1f : .7f);
      const int n = corn == "curve" ? 10 : 1;
      const auto at = [&](int i) { return vec2{w * .5f - r + 2 * r * i / n, top + (n > 1 ? h * sinf(PI * i / n) : h)}; };
      for (int i = 0; i < n; i++) {
        const vec2 a = at(i), b = at(i + 1);
        m.st = wall;
        m.quad({a.x, top, .02f}, {b.x, top, .02f}, {b.x, b.y, .02f}, {a.x, a.y, .02f});
        m.quad({b.x, top, -.3f}, {a.x, top, -.3f}, {a.x, a.y, -.3f}, {b.x, b.y, -.3f});
        m.st = S(cor, M_PLAIN, .7f);
        m.quad({a.x, a.y - .05f, .28f}, {b.x, b.y - .05f, .28f}, {b.x, b.y + .28f, .28f}, {a.x, a.y + .28f, .28f});
        m.quad({a.x, a.y + .28f, .28f}, {b.x, b.y + .28f, .28f}, {b.x, b.y + .28f, -.32f}, {a.x, a.y + .28f, -.32f});
        m.quad({b.x, b.y - .05f, -.32f}, {a.x, a.y - .05f, -.32f}, {a.x, a.y + .28f, -.32f}, {b.x, b.y + .28f, -.32f});
        m.quad({b.x, b.y - .05f, .28f}, {a.x, a.y - .05f, .28f}, {a.x, a.y - .05f, .02f}, {b.x, b.y - .05f, .02f});
      }
      if (n == 1)
        for (float s : {w * .5f - r, w * .5f + r}) m.st = wall, m.bbox({s - .02f, top, -.3f}, {s + .02f, top + h, .02f}, 0);
      if (corn == "curve") {
        if (pil > 0)
          for (float x : {0.f, w - pil}) m.st = S(k.ink("pil", 0), M_BRICK, .85f, 0, .5f), m.bbox({x + .02f, top - .3f, -.3f}, {x + pil - .02f, top + h + .5f, .14f}, 0);
        return;
      }
    }
    if (corn == "gable") {  // a pointed one in the middle
      const float r = w * .24f, h = k.num("tall", 2), c = w * .5f;
      m.st = wall;
      m.quad({c - r, top, .02f}, {c + r, top, .02f}, {c, top + h, .02f}, {c, top + h, .02f});
      m.quad({c + r, top, -.3f}, {c - r, top, -.3f}, {c, top + h, -.3f}, {c, top + h, -.3f});
      m.st = S(cor, M_PLAIN, .7f);
      for (float s : {-1.f, 1.f}) {
        const vec3 A{c + s * (r + .15f), top, 0}, B{c, top + h, 0}, U{0, .28f, 0}, f{0, 0, .28f}, b{0, 0, -.32f};
        const auto q = [&](vec3 a, vec3 b_, vec3 c_, vec3 d) { s < 0 ? m.quad(a, b_, c_, d) : m.quad(b_, a, d, c_); };
        q(A + f, B + f, B + f + U, A + f + U), q(A + f + U, B + f + U, B + b + U, A + b + U), q(B + b, A + b, A + b + U, B + b + U), q(B + f, A + f, A + b, B + b);
      }
    }
    m.st = S(cor, M_PLAIN, .7f);
    if (!fine) return m.bbox({.03f, top - .32f, 0}, {w - .03f, top + .06f, d}, 0);
    m.bbox({.03f, top - .32f, 0}, {w - .03f, top - .2f, d * .62f}, 0), m.bbox({.03f, top - .2f, 0}, {w - .03f, top - .04f, d * .88f}, 0), m.bbox({.03f, top - .04f, 0}, {w - .03f, top + .03f, d}, 0);  // its mouldings
    m.st = S(rgb(cor) * .8f, M_METAL, .6f);
    m.bbox({.03f, top + .03f, -.34f}, {w - .03f, top + .06f, d + .02f}, 0);
    if (corn != "bracket") return;
    Rng q(seed * 53 + 9);  // no two rows of brackets alike
    const int n = std::max(3, (int)roundf(w / q.r(.5f, 1.5f)));
    const float bw = q.r(.05f, .1f), bh = q.r(.34f, .6f), bd = d * q.r(.55f, .8f);
    const bool two = q.chance(.3f), scroll = q.chance(.7f);
    m.st = S(cor, M_PLAIN, .7f);
    for (int i = 0; i < n; i++)
      for (int j = 0; j <= two; j++) {
        const float x = .16f + (w - .32f) * i / (n - 1) + (two ? j ? .15f : -.02f : 0) * (i + 1 < n ? 1 : -1);
        m.bbox({x - bw, top - .32f - bh * (scroll ? .45f : 1), 0}, {x + bw, top - .32f, bd}, 16);
        if (scroll) m.quad({x - bw, top - .32f - bh, .03f}, {x + bw, top - .32f - bh, .03f}, {x + bw, top - .32f - bh * .45f, bd}, {x - bw, top - .32f - bh * .45f, bd}), m.bbox({x - bw, top - .32f - bh, 0}, {x + bw, top - .32f - bh * .45f, bd * .45f}, 16);
      }
    const float fz = top - .34f - bh;
    m.bbox({.03f, fz - .13f, 0}, {w - .03f, fz, .1f}, 16);
    if (n > 5 && !two && q.chance(.5f))
      for (int i = 0; i + 1 < n; i++) {  // boards between them
        const float a = .16f + (w - .32f) * i / (n - 1) + bw + .06f, b = .16f + (w - .32f) * (i + 1) / (n - 1) - bw - .06f;
        if (b - a > .15f) m.bbox({a, fz + .07f, 0}, {b, top - .39f, .05f}, 16);
      }
  }
