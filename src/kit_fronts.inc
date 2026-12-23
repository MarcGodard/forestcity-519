  // ---- one real shop front over its shop, as tools/cities/<name>.json has it under "fronts" by the name on the board ----
  // wall mat    colour, brick (usual) stone plain metal           rows  from the first floor up, "kind:how many", kinds flat seg arch wide none; "seg:4,arch:4"
  // ww wh       width of a window in metres, its share of a floor  trim  colour round the windows    frame  of the sashes    sill
  // row         how high a floor may be, 3.9 m if it does not say: for the one tall window of a theatre
  // band pil    strips between floors, piers at both ends          cor   cornice, corn: flat bracket curve step mansard none; roof: of the mansard
  // up head     metres of wall over the roof, over the top row     panel  colour of a board over the top row
  // all          any value: the other walls on a street look the same
  // bg fg trim font awn base say   board, letters, woodwork, type, awning, ground floor, what is on the board        w  how wide it is, over plain neighbours
  void knownWindow(MB &m, const std::string &kind, float x, float y, float w, float h, const TownLook &k, int cell, bool fine) {
    const unsigned trim = k.ink("trim", 0xd8ccb4), frame = k.ink("frame", 0x2a2a2c);
    const bool arched = kind == "arch", seg = kind == "seg";
    const float a = x - w * .5f, b = x + w * .5f, up = y + h - (arched ? w * .5f : 0);
    if (arched) {
      if (fine) arch(m, x, y - .02f, w + .3f, h + .17f, .05f, S(trim, M_STONE, .8f, 0, .5f), false, 6);
      arch(m, x, up - .01f, w, w * .5f + .01f, .09f, S(0x39464e, M_PLAIN, .12f), false, 6);
    }
    m.st = S(0xffffff, M_WINDOW, .1f);
    const float u = cell * 3.1f + (3.1f - w) * .5f, v = 3.f * (cell % 7) + .4f;
    m.quadUV({a, y, .09f}, {b, y, .09f}, {b, up, .09f}, {a, up, .09f}, {u, v, u + w, v + (up - y)});
    if (!fine) return;
    m.st = S(frame, M_PLAIN, .6f);
    for (float q : {a, b - .07f}) m.bbox({q, y, 0}, {q + .07f, up, .15f}, 28);
    m.bbox({a + .07f, y, 0}, {b - .07f, y + .07f, .15f}, 19);
    m.bbox({a + .07f, y + (up - y) * .52f, 0}, {b - .07f, y + (up - y) * .52f + .06f, .13f}, 19);
    if (!arched) m.bbox({a + .07f, up - .07f, 0}, {b - .07f, up, .15f}, 19);
    m.st = S(trim, M_STONE, .8f, 0, .5f);
    m.bbox({a - .12f, y - .16f, 0}, {b + .12f, y, .2f}, 16);  // sill
    if (seg) {                                               // a flat arch of bricks over it
      const float r = w * .5f + .16f;
      std::vector<vec2> o;
      for (int i = 0; i <= 6; i++) o.push_back({x - r + 2 * r * i / 6, up + .2f + .18f * sinf(PI * i / 6)});
      for (int i = 0; i < 6; i++) m.quad({o[i].x, up, .1f}, {o[i + 1].x, up, .1f}, {o[i + 1].x, o[i + 1].y, .1f}, {o[i].x, o[i].y, .1f});
    } else if (kind == "flat")
      m.bbox({a - .12f, up, 0}, {b + .12f, up + .24f, .12f}, 16);
  }
  void knownFront(MB &m, const TownLook &k, float w, float G, float total, int seed, bool fine) {
    const Finish wall = townMat(k, k.ink("wall", 0xb8a884), "brick");
    const std::string corn = k.get("corn", "bracket");
    const unsigned cor = k.ink("cor", 0x3c3632);
    const float top = total + k.num("up", corn == "none" ? .5f : .9f), head = k.num("head", 0);
    m.st = wall;
    flatWall(m, 0, w, G, top, .02f);
    m.quad({w, total, -.3f}, {0, total, -.3f}, {0, top, -.3f}, {w, top, -.3f});
    m.quad({0, top, .02f}, {w, top, .02f}, {w, top, -.3f}, {0, top, -.3f});
    for (float s : {.02f, w - .02f}) m.quad({s, total, -.3f}, {s, total, .02f}, {s, top, .02f}, {s, top, -.3f}), m.quad({s, total, .02f}, {s, total, -.3f}, {s, top, -.3f}, {s, top, .02f});
    std::vector<std::pair<std::string, int>> rows;
    for (const char *p = k.get("rows", "flat:3,flat:3"); *p;) {
      const char *c = strchr(p, ':'), *e = strchr(p, ',');
      if (!c || (e && c > e)) break;
      rows.push_back({std::string(p, c), clampf(atoi(c + 1), 1, 24)});
      if (!e) break;
      p = e + 1;
    }
    const float dens = k.has("all") ? w / std::max(1.f, k.num("w", w)) : 1;
    const float pil = k.has("pil") ? .5f : 0, edge = pil + .25f, F = std::min(k.num("row", 3.9f), (total - head - G) / std::max<size_t>(1, rows.size()));  // lower than its neighbours: bare wall over it
    for (size_t r = 0; r < rows.size(); r++) {
      const std::string &kind = rows[r].first;
      const int n = std::max(1, std::min((int)roundf(rows[r].second * (kind == "wide" ? 1 : dens)), (int)((w - 2 * edge) / 1.3f)));
      const float y = G + r * F, pitch = (w - 2 * edge) / n, wide = kind == "wide" ? pitch - .1f : std::min(k.num("ww", 1.15f), pitch - .35f), high = std::min(k.has("row") ? 6.f : 2.75f, F * k.num("wh", kind == "wide" ? .7f : .6f));
      if (r && k.has("band")) {
        m.st = S(k.ink("band", 0), M_STONE, .8f, 0, .5f);
        m.bbox({pil, y - .12f, 0}, {w - pil, y + .12f, .1f}, 16);
      }
      if (kind == "none" || wide < .3f) continue;
      for (int i = 0; i < n; i++) knownWindow(m, kind, edge + (i + .5f) * pitch, y + (F - high) * .52f, wide, high, k, (seed * 13 + (int)r * 31 + i) % 600, fine);
    }
    if (k.has("panel")) {
      const float y = total - std::max(head, .9f) + .1f, e = std::min(1.2f, w * .16f);
      m.st = S(k.ink("panel", 0), M_STONE, .8f, 0, .5f);
      m.bbox({e, y, 0}, {w - e, top - .55f, .08f}, 16);
    }
    if (pil > 0) {
      m.st = S(k.ink("pil", 0), k.is("mat", "stone") ? M_STONE : M_BRICK, .85f, 0, .5f);
      for (float x : {0.f, w - pil}) m.bbox({x + .02f, G, 0}, {x + pil - .02f, top - .3f, .14f}, 16 | 4);
    }
    if (corn == "none") {
      m.st = S(cor, M_PLAIN, .7f);
      m.bbox({.03f, top, -.33f}, {w - .03f, top + .1f, .1f}, 0);
      return;
    }
    m.st = S(cor, M_PLAIN, .7f);
    if (corn == "mansard") {
      const float h = k.num("tall", 2.3f);
      m.bbox({.03f, top - .3f, 0}, {w - .03f, top, .4f}, 16);
      m.st = S(k.ink("roof", 0x3a3c40), M_METAL, .6f, 0, .3f);
      m.quad({.03f, top, .3f}, {w - .03f, top, .3f}, {w - .03f, top + h, -.7f}, {.03f, top + h, -.7f});
      m.quad({w - .03f, total, -2}, {.03f, total, -2}, {.03f, top + h, -.7f}, {w - .03f, top + h, -.7f});
      for (float s : {.03f, w - .03f}) m.quad({s, total, .3f}, {s, total, -2}, {s, top + h, -.7f}, {s, top + h, -.71f}), m.quad({s, total, -2}, {s, total, .3f}, {s, top + h, -.71f}, {s, top + h, -.7f});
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
    m.st = S(cor, M_PLAIN, .7f);
    m.bbox({.03f, top - .32f, 0}, {w - .03f, top + .06f, d}, 0);
    if (!fine || corn != "bracket") return;
    for (float x = .35f; x < w - .25f; x += .8f) m.bbox({x - .09f, top - .8f, 0}, {x + .09f, top - .32f, d * .75f}, 16);
    m.bbox({.03f, top - .95f, 0}, {w - .03f, top - .8f, .12f}, 16);
  }
