  // ---- one real shop front over its shop, as tools/cities/<name>.json has it under "fronts" by the name on the board ----
  // wall mat    colour, brick (usual) painted stone plain metal           rows  from the first floor up, "kind:how many", kinds flat seg arch wide none; "seg:4,arch:2-2": in groups; "0": one floor
  // h G         height of the roof and of the ground floor, else 4.1 m and what the rows need; the bake cuts a house of that size and "w" out of the block
  // ww wh       width of a window in metres, its share of a floor  trim  colour round the windows    frame  of the sashes
  // row         how high a floor may be, 3.9 m if it does not say: for the one tall window of a theatre
  // band pil    strips between floors, piers at both ends          cor   cornice, corn: flat bracket curve step gable mansard none; roof: of the mansard
  // up head     metres of wall over the roof, over the top row     panel  colour of a board over the top row
  // all          any value: the other walls on a street look the same
  // sidewall     a named look for the other street walls of such a corner or shared row
  // attic        width of the flat head of a gable with two windows. oriel: centre of a roofed bay as a fraction of the front. dormrise: peak over each dormer
  // entry        x,z of the entrance, e.g. on a cut corner. With several tenants, depth limits how far back its roof goes
  // sideentry    x,z of a door round the corner from the wall used to measure the shop
  // ridge        depth of a pitched roof behind a full width gable, tall its rise. For a gable over a mansard give its width as gablew and the slope height as mansard
  // crossroof    depth of a roof with its ridge parallel to the street. gableglass: glass colour for panes in a front gable
  // bay          projecting window, depth given by projection. picture is a single broad pane
  //              On a shared shop row, baysize is the usual ground floor shop width
  // bg fg trim font awn base say   board, letters, woodwork, type, awning, ground floor, what is on the board        w  how wide it is, kept unless what is left beside it is too narrow for a shop
  // in          metres of bare wall beside the upper windows, for each row from below: "0,1.4"          dorm  how many dormers in the mansard
  // shut wawn   colour of shutters beside the upper windows, of awnings over them; wstripe  second colour of a striped one. wrows limits awnings to that many rows from below
  // The ground floor and the sign have keys of their own: kit_ground.inc. Ornament, stairs, flags and the like: kit_parts.inc
  // Hamilton Road and the short return round the corner. Leave the actual
  // entrance to the ground plan so it and the shop point always move together.
  static void pawnWall(MB m, float w, float G, float H, const TownLook &k, bool main, bool fine) {
    const Finish grey = S(0x686b77, M_PLAIN, .88f), dark = S(0x414450, M_PLAIN, .8f);
    const Finish frame = S(0x24242a, M_METAL, .56f), glass = S(0x344352, M_METAL, .29f, .012f, .35f);
    m.st = grey;
    flatWall(m, 0, w, main ? G : -.28f, H + .47f);
    m.st = dark;
    m.box({w * .5f, H + .47f, 0}, {w * .5f, .06f, .12f});
    if (!main) flatWall(m, 0, w, -.28f, 1.45f, .027f);
    m.box({w * .5f, 3.52f, .05f}, {w * .5f, .092f, .091f});
    m.box({w * .5f, H - .52f, .05f}, {w * .5f, .114f, .091f});
    if (w < 4) return;
    auto sash = [&](float u, float width, bool tall) {
      const float bottom = tall ? 4.42f : 4.89f, top = 6.36f;
      m.st = frame;
      flatWall(m, u - width, u + width, bottom, top, .062f);
      m.st = glass;
      for (float d : {-.5f, .5f}) {
        const float x = u + d * width;
        flatWall(m, x - width * .44f, x + width * .44f, bottom + .067f, top - .067f, .077f);
      }
      m.st = dark;
      m.box({u, bottom - .06f, .084f}, {width + .082f, .067f, .12f});
      if (fine) {
        m.st = frame;
        flatWall(m, u - width, u + width, bottom + .78f, bottom + .83f, .091f);
      }
    };
    if (main && w > 24) {
      for (float x : {1.98f, 5.76f, 9.49f, 12.97f}) sash(x, .79f, false);
      for (int i = 0; i < 6; ++i) sash(16.26f + (w - 17.56f) * i / 5, .51f, true);
      m.st = dark;
      for (float x : {.29f, 7.48f, 14.69f, 21.73f, w - .28f})
        m.box({x, 5.48f, .036f}, {.103f, 1.91f, .12f});
      // The painted skirt stops at the two openings in the plan.
      for (auto &bay : groundPlan(k.get("plan"), 0, w, false, true))
        if (!bay.open()) flatWall(m, bay.a, bay.b, -.21f, 1.45f, .031f);
    } else {
      const int n = std::max(1, int(w / 5));
      for (int i = 0; i < n; ++i) {
        const float c = w * (i + .5f) / n;
        for (float d : {-.96f, .96f}) sash(c + d, .51f, true);
        m.st = dark;
        m.box({i * w / n + .18f, 3.74f, .07f}, {.12f, 3.75f, .11f});
      }
      m.st = dark;
      m.box({w - .22f, 3.74f, .07f}, {.13f, 3.75f, .11f});
    }
    for (float x : {1.13f, w - 1.13f}) {
      disc(m, x, H - .045f, .159f, .09f, grey, 12);
      disc(m, x, H - .045f, .123f, .1f, frame, 12);
    }
  }
  void knownWindow(MB &m, const std::string &kind, float x, float y, float w, float h, const TownLook &k, int cell, bool fine, int row) {
    const unsigned trim = k.ink("trim", 0xd8ccb4), frame = k.ink("frame", 0x2a2a2c);
    const bool arched = kind == "arch", seg = kind == "seg";
    const float a = x - w * .5f, b = x + w * .5f, up = y + h - (arched ? w * .5f : 0), rev = reveal(kind);
    if (kind == "bay" || kind == "picture") {
      const bool bay = kind == "bay";
      const float d = bay ? k.num("projection", .65f) : fine ? -.07f : .09f, bevel = std::min(.4f, .18f * w);
      const vec3 p[] = {{a, y, .02f}, {a + bevel, y, d}, {b - bevel, y, d}, {b, y, .02f}};
      const vec3 v{0, h, 0};
      const float u = cell * 3.1f + .12f, t = 3.3f * (cell % 7) + .3f;
      m.st = S(0xffffff, M_WINDOW, .1f);
      if (bay) {
        for (int j = 0; j < 3; j++)
          m.quadUV(p[j], p[j + 1], p[j + 1] + v, p[j] + v, {u, t, u + len(p[j + 1] - p[j]), t + std::min(h, 2.8f)});
      } else m.quadUV({a, y, d}, {b, y, d}, {b, up, d}, {a, up, d}, {u, t, u + 2.85f, t + 2.78f});
      if (!bay && !fine) return;
      if (!bay && k.is("corn", "saffron")) {
        m.st = S(0x444654, M_METAL, .46f);
        for (int i = 1; i < 5; ++i) {
          const float l = a + w * i / 5;
          m.bbox({l - .021f, y, d}, {l + .021f, up, d + .09f}, 16);
        }
      }
      m.st = S(frame, M_METAL, .42f);
      for (int j = 0; j < 4; j += bay ? 1 : 3) {
        const vec3 q = p[j];
        m.bbox({q.x - .05f, y, q.z - .13f}, {q.x + .05f, up, q.z + .05f});
      }
      if (bay && fine) {
        const vec3 bar = v * .68f;
        for (int j = 0; j < 3; j++) strut(m, p[j] + bar, p[j + 1] + bar, .075f, .085f);
      }
      m.st = S(trim, M_METAL, .5f);
      for (float yy : {y - .15f, up - .02f}) m.bbox({a - .08f, yy, -.14f}, {b + .08f, yy + .17f, d + .16f}, 16);
      return;
    }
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
      for (float q : {a - t - .06f, b + .06f}) {
        m.bbox({q, y, 0}, {q + t, up, fine ? .07f : .1f}, 16);
        if (fine && k.has("coinshop")) {
          for (float u = y + .04f; u < up - .03f; u += .067f)
            m.bbox({q + .021f, u, .07f}, {q + t - .021f, u + .02f, .093f}, 16);
          m.box({q + t * .5f, y + .5f * h, .085f}, {t * .5f, .042f, .018f});
        }
      }
      if (fine && k.has("coinshop")) {
        m.st = S(0x26333b, M_WOOD, .67f);
        m.box({x, y - .173f, .062f}, {w * .5f, .135f, .061f});
        shopName(m, "C. 1863", 10, x, y - .173f, .131f, w * .69f, .154f, 0xe4cfad);
      }
    }
    if (k.has("wawn") && row < k.num("wrows", 99)) {
      m.st = S(k.ink("wawn", 0), M_CLOTH, .9f);
      const float p = a - .15f, q = b + .15f, t = up + .15f, u_ = up - .5f, d = .75f;
      const int n = fine && k.has("wstripe") ? std::max(4, (int)(w / .18f)) : 1;
      const float drop = n > 1 ? .02f : 0;  // keep the plain underside clear of the stripes
      m.quad({q, u_ - drop, d}, {p, u_ - drop, d}, {p, t - drop, .03f}, {q, t - drop, .03f});
      for (int i = 0; i < n; i++) {
        const float e = lerp(p, q, (float)i / n), g = lerp(p, q, (i + 1.f) / n);
        m.st = S(i & 1 ? k.ink("wstripe", 0) : k.ink("wawn", 0), M_CLOTH, .9f);
        m.quad({e, u_, d}, {g, u_, d}, {g, t, .03f}, {e, t, .03f});
      }
      m.st = S(k.ink("wawn", 0), M_CLOTH, .9f);
      m.quad({p, u_ - .14f, d}, {q, u_ - .14f, d}, {q, u_, d}, {p, u_, d});
      if (k.has("wstripe"))  // closed ends
        for (float x : {p, q}) {
          const vec3 a0{x, u_ - .14f, d}, a1{x, u_, d}, b1{x, t, .03f}, b0{x, u_ - .14f, .03f};
          m.quad(a0, a1, b1, b0), m.quad(b0, b1, a1, a0);
        }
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
  void dormers(MB &m, const TownLook &k, float w, float top, float h, int seed, float depth) {
    const int dorm = (int)k.num("dorm", 0);
    const float e = std::min(k.num("dormw", 1.24f) * .5f, w / std::max(1, dorm) * .36f), y0 = top + .3f, y1 = top + h * .74f;
    for (int i = 0; i < dorm; i++) {  // little houses in the slope, a window in each
      const float x = w * (i + .5f) / dorm;
      m.st = S(k.ink("cor", 0x3c3632), M_PLAIN, .7f);
      m.bbox({x - e, y0, -depth}, {x + e, y1, .26f}, 0);
      m.bbox({x - e - .1f, y1, -depth}, {x + e + .1f, y1 + .14f, .36f}, 0);
      if (const float rise = k.num("dormrise", 0); rise > 0)
        ridge(m.X * mTrans({x, 0, 0}) * mYaw(PI / 2), -depth - .13f, .32f, 0, e, y1 + .14f, rise, S(k.ink("roof", k.ink("roofcol", 0x434443)), M_ROOF, .85f), m.st, .11f);
      m.st = S(0xffffff, M_WINDOW, .1f);
      const float a = x - e + .14f, b = x + e - .14f, u = ((seed * 7 + i) % 600) * 3.1f + .9f;
      m.quadUV({a, y0 + .12f, .27f}, {b, y0 + .12f, .27f}, {b, y1 - .1f, .27f}, {a, y1 - .1f, .27f}, {u, .4f, u + b - a, .4f + y1 - y0 - .22f});
    }
  }
  // Richmond Street brewpub. The service bay takes the last four metres of the shop.
  void brewery(MB &m, const TownLook &k, float w, float y, bool fine) {
    const float c = (w - 4) * .5f, depth = k.num("ridge", 9), rise = k.num("tall", 1.6f);
    const Finish trim = S(k.ink("cor", 0x33261f), M_WOOD, .68f), steel = S(0xbcbec0, M_METAL, .28f, 0, .7f);
    const auto peak = [&](float a, float b, bool door) {
      const vec3 l{a, y, .22f}, r{b, y, .22f}, p{(a + b) * .5f, y + (door ? 1.28f : rise), .22f}, z{0, 0, -depth};
      m.st = S(k.ink("roof", 0x413934), M_ROOF, .86f);
      m.quad(l, p, p + z, l + z), m.quad(p, r, r + z, p + z);
      m.st = trim;
      m.quad(r + z, l + z, p + z, p + z);
      m.st = door ? trim : S(k.ink("gableglass", 0x35414a), M_PLAIN, .18f);
      m.quad(l, r, p, p);
      m.st = trim;
      strut(m, l, p, .19f, .25f), strut(m, p, r, .19f, .25f);
      m.box(p, {.085f, .085f, .125f});
      m.bbox({a, y - .14f, -.12f}, {b, y + .07f, .32f}, 0);
      if (!door) for (int i = 1; i < 4; i++) {
        const float x = a + (b - a) * i / 4;
        m.bbox({x - .065f, y, .12f}, {x + .065f, y + (i == 2 ? rise : .5f * rise), .3f}, 0);
      }
    };
    peak(0, c - 1.28f, false), peak(c - 1.28f, c + 1.28f, true), peak(c + 1.28f, w - 4, false);
    disc(m, c, y + .36f, .61f, .39f, S(0x211e1d, M_METAL, .5f));
    disc(m, c, y + .36f, .49f, .42f, S(0xf6f1dd, M_PLAIN, .5f, .18f));
    m.st = trim;
    for (int i = -1; i <= 1; i++)
      strut(m, {c - .22f + i * .16f, y + .66f, .45f}, {c + .22f + i * .16f, y + .06f, .45f}, .065f, .035f);
    for (float x : {c - 1.22f, c + 1.22f}) {
      m.bbox({x - .08f, .91f, .02f}, {x + .08f, y, .22f}, 0);
      strut(m, {x, 1.83f, .1f}, {x, 1.83f, .65f}, .08f, .08f);
      strut(m, {x, 1.83f, .65f}, {x, 1, 2.28f}, .08f, .08f);
      for (float d : {.65f, 2.28f}) m.cyl({x, -.55f, d}, {x, d < 1 ? 1.83f : 1.f, d}, .044f, .044f, 6);
    }
    // Flight beside the two conical tanks.
    for (int i = 0; i < 12; i++) {
      const float z = (12 - i) * .22f;
      const vec3 a{w - 4, -.55f, z - .22f}, b{w - 3.08f, (i + 1) * .18f, z};
      m.bbox(a, b, 4);
      if (fine) hold(m, a, b, SF_BRICK, false);
    }
    for (float x : {w - 4, w - 3.08f}) {
      strut(m, {x, 3.1f, 0}, {x, .96f, 2.64f}, .09f, .09f);
      for (int j = 0; j <= 6; j++) m.cyl({x, 2.16f - .36f * j, j * .44f}, {x, 3.1f - .36f * j, j * .44f}, .03f, .03f, 5);
    }
    m.bbox({w - 4, 2.16f, 0}, {w - 3.08f, 4.32f, .1f}, 16);
    m.bbox({w - 3, 3.3f, 0}, {w, 3.47f, 1.69f}, 0);
    for (int j = 0; j <= 12; j++) {
      const float x = w - 3 + j * .245f;
      m.bbox({x, 3.47f, 1.59f}, {x + .055f, 4.42f, 1.65f}, 0);
    }
    m.bbox({w - 3, 4.42f, 1.55f}, {w, 4.5f, 1.69f}, 0);
    m.st = S(0x35414a, M_PLAIN, .18f);
    flatWall(m, w - 3.9f, w - 3.18f, 2.33f, 4.15f, .12f);
    m.st = steel;
    for (float x : {w - 2.3f, w - .84f}) {
      m.cyl({x, .68f, .86f}, {x, 1.53f, .86f}, .1f, .68f, 16);
      m.cyl({x, 1.53f, .86f}, {x, 2.92f, .86f}, .68f, .68f, 16);
      m.cyl({x, 2.92f, .86f}, {x, 3.16f, .86f}, .68f, .12f, 16);
      for (float dx : {-.47f, .47f}) m.cyl({x + dx, -.55f, .86f}, {x + dx, 1.55f, .86f}, .055f, .055f, 6);
    }
    if (fine) hold(m, {w - 3, 0, 0}, {w, 3, 1.7f}, SF_METAL, false);
    for (float x : {w - 2.78f, w - .32f}) m.bbox({x - .065f, -.55f, 2.48f}, {x + .065f, 1.34f, 2.61f}, 0);
    m.st = S(0xbb7030, M_WOOD, .7f);
    m.bbox({w - 3.05f, .3f, 2.6f}, {w - .05f, 1.44f, 2.71f}, 0);
    shopName(m, "TOBOGGAN", 2, w - 1.55f, .89f, 2.74f, 2.67f, .57f, 0x201918);
    if (fine) hold(m, {w - 3.05f, .3f, 2.54f}, {w - .05f, 1.44f, 2.71f}, SF_WOOD, false);
  }
  // King Street, three strips of red light interrupted by the raised centre panel.
  static void supperFront(MB &m, float w, float G, float top, const TownLook &k) {
    const float a = .39f * w, b = .625f * w, high = top - .94f;
    const Finish trim = S(0x17151a, M_METAL, .55f);
    m.st = trim;
    m.bbox({a, G - .7f, 0}, {b, top + .46f, .26f}, 0);
    m.bbox({a - .26f, G - .7f, 0}, {a, top + 1.04f, .32f}, 0);
    m.bbox({w * .245f, G - .79f, 0}, {w, G - .54f, .42f}, 0);
    m.st = S(0x303645, M_PLAIN, .18f);
    flatWall(m, b, w - .3f, G, high, .065f);
    m.st = trim;
    for (int i = 0; i <= 4; i++) {
      const float x = lerp(b, w - .3f, i * .25f);
      m.box({x, (high + G) * .5f, .11f}, {.045f, (high - G) * .5f, .06f});
    }
    m.box({(b + w - .3f) * .5f, (high + G) * .5f, .11f}, {(w - .3f - b) * .5f, .046f, .06f});
    // Red up and down lights on the brick beside the sign at Vice.
    for (float u : {.084f, .197f, .310f}) {
      const float x = w * u, y = lerp(G, high, .53f);
      m.st = trim;
      m.box({x, y, .11f}, {.084f, .135f, .084f});
      m.st = S(0xff2433, M_GLOW, .43f, .86f);
      for (float s : {-1.f, 1.f}) m.box({x, y + .152f * s, .11f}, {.077f, .023f, .077f});
    }
    m.st = S(k.ink("cor", 0xf42634), M_GLOW, .42f, .8f);
    for (int i = 0; i < 3; i++) {
      const float y = top - .29f - i * .15f;
      m.bbox({.26f, y, .05f}, {a - .41f, y + .055f, .11f}, 0);
      m.bbox({b + .14f, y, .05f}, {w - .26f, y + .055f, .11f}, 0);
    }
  }
  // Mill Street entrance to the Ceeps, on the low wing behind the tavern.
  void millEntrance(MB &m, float w, float top, bool fine) {
    const float x = w * .46f, deck = .78f;
    const Finish wall = S(0x292a2b, M_BRICK, .9f, 0, .75f), iron = S(0x202427, M_METAL, .56f),
                 trim = S(0xd7d0c4, M_PLAIN, .68f), frame = S(0x252826, M_PLAIN, .52f),
                 cloth = S(0x191c20, M_CLOTH, .86f);
    const auto pane = [&](float u, float r, float y, float end, float z) {
      // A view across the bar, above the raised landing.
      m.st = S(0xffffff, M_SHOPWIN, 26.f / 32, .19f, 16.f / 24);
      const float s = 44 * 25.2f + 12 + u - x;
      m.quadUV({u - r, y, z}, {u + r, y, z}, {u + r, end, z}, {u - r, end, z}, {s - r, y - deck, s + r, end - deck});
    };
    m.st = wall;
    flatWall(m, 0, w, -.48f, top, .022f);
    m.st = iron;
    m.bbox({.02f, top - .13f, -.26f}, {w - .02f, top + .08f, .13f}, 4);
    for (float dx : {-7.53f, -3.87f, 3.66f, 6.59f, 9.21f}) {
      const float u = x + dx;
      if (u < 1.12f || u > w - 1.12f) continue;
      m.st = dx > 5 ? frame : trim;
      m.bbox({u - 1.02f, 1.96f, 0}, {u + 1.02f, 3.55f, .095f}, 16);
      pane(u, .9f, 2.07f, 3.44f, .108f);
      m.st = iron;
      m.box({u, 2.75f, .122f}, {.024f, .69f, .021f});
    }
    m.st = frame;
    m.bbox({x - 1.58f, deck, 0}, {x + 1.58f, 3.46f, .11f}, 16);
    for (int i = -1; i <= 1; ++i) {
      const float u = x + i;
      m.st = iron;
      m.bbox({u - .48f, deck, .11f}, {u + .48f, 3.35f, .16f}, 16);
      pane(u, .36f, 1.89f, 3.19f, .18f);
      m.st = trim;
      m.box({u + .405f, 1.8f, .204f}, {.016f, .23f, .025f});
    }
    // Half barrel from the wall to the foot of the steps.
    const auto edge = [&](int i, float z) {
      const float a = i * PI / 16;
      return vec3{x - 1.62f * cosf(a), 3.55f + 1.34f * sinf(a), z};
    };
    m.st = cloth;
    for (int i = 0; i < 16; ++i) {
      const vec3 a = edge(i, 0), b = edge(i, 2.49f), c = edge(i + 1, 2.49f), d = edge(i + 1, 0);
      m.quad(a, b, c, d);
      m.quad(d, c, b, a);
      m.quad({b.x, 3.48f, b.z}, {c.x, 3.48f, c.z}, c, b);
      m.quad(b, c, {c.x, 3.48f, c.z}, {b.x, 3.48f, b.z});
    }
    shopName(m, "CEEPS", 2, x, 4.03f, 2.52f, 2.12f, .56f, 0xf4efe5, .31f);
    const auto slab = [&](vec3 a, vec3 b) {
      m.st = S(0x706d67, M_STONE, .89f);
      m.bbox(a, b, 4);
      hold(m, a, b, SF_BRICK, false);
    };
    slab({x - 2.22f, -.17f, 0}, {x + 5.98f, deck, 1.04f});
    for (int i = 0; i < 4; ++i)
      slab({x - 2.22f, -.17f, 1.04f + i * .33f}, {x + 2.22f, deck * (4 - i) / 5, 1.37f + i * .33f});
    m.st = iron;
    for (float a : {x - 2.17f, x + 2.17f}) {
      const vec3 p{a, deck + .95f, 1}, q{a, 1.02f, 2.32f};
      m.cyl({a, p.y, 0}, p, .04f, .04f, 6, true);
      m.cyl(p, q, .04f, .04f, 6, true);
      for (vec3 u : {p, q}) m.cyl({a, 0, u.z}, u, .038f, .038f, 6, false);
      hold(m, {a - .04f, 0, 0}, {a + .04f, p.y, 2.32f}, SF_METAL);
    }
    for (float y : {deck + .14f, deck + .95f})
      m.box({x + 4.07f, y, 1}, {1.91f, .04f, .06f});
    for (int i = 1; i <= 20; i++)
      if (fine || i % 5 == 0) m.box({x + 2.17f + i * .188f, deck + .47f, 1}, {.024f, .5f, .024f});
    m.box({x + 5.93f, deck + .95f, .5f}, {.04f, .04f, .5f});
    hold(m, {x + 2.17f, deck, .95f}, {x + 5.98f, deck + .99f, 1.05f}, SF_METAL);
    hold(m, {x + 5.89f, deck, 0}, {x + 5.98f, deck + .99f, 1}, SF_METAL);
  }
  // The pale stone pair on Dundas. The Capitol has one tall gridded
  // opening behind columns. Bowles has a ribbon of glass between panels.
  static void dundasStone(MB &m, const TownLook &k, float w, float G, float top, bool fine) {
    const bool theatre = k.is("stonework", "capitol");
    const float x = w * .5f, left = w * (theatre ? .246f : .235f), right = w - left;
    const float sill = G + (theatre ? .27f : 1.13f), head = top - (theatre ? 2.78f : 2.56f);
    const Finish cream = S(0xd7cbb7, M_STONE, .82f), shade = S(0x928270, M_STONE, .81f),
                 pale = S(0xe1d6c4, M_PLAIN, .76f), sash = S(0xd3d3cd, M_METAL, .43f);
    const auto ledge = [&](float a, float b, float y, float h, float d, Finish f) {
      m.st = f;
      m.bbox({a, y, .015f}, {b, y + h, d}, 16);
    };
    ledge(left - .12f, right + .12f, sill - .12f, head - sill + .24f, .075f, shade);
    ledge(left - .18f, right + .18f, sill - .16f, .14f, .27f, cream);
    ledge(left, right, sill, head - sill, .088f, S(theatre ? 0xb3bdc2 : 0x8298a8, M_PLAIN, .25f));
    const int panes = theatre ? 14 : 4;
    if (!theatre) ledge(left, right, sill, .71f, .093f, S(0x39434b, M_PLAIN, .3f));
    for (int i = 0; i <= panes; ++i) {
      const float u = lerp(left, right, (float)i / panes);
      ledge(u - .03f, u + .03f, sill, head - sill, .137f, sash);
    }
    for (int i = 1; i <= (theatre ? 4 : 1); ++i)
      ledge(left, right, theatre ? lerp(sill, head, i * .2f) : sill + .7f, .064f, .146f, sash);
    ledge(.03f, w - .03f, G + .08f, .092f, .23f, pale);
    if (!theatre) {
      for (float y : {G + .49f, G + .76f, head + .24f, top - 1.35f, top - 1.11f}) {
        ledge(.03f, w - .03f, y - .07f, .075f, .13f, shade);
        ledge(.02f, w - .02f, y, .12f, .23f, cream);
      }
      for (float u : {.12f * w, .88f * w}) {
        const float r = .087f * w;
        ledge(u - r, u + r, sill, head - sill, .07f, shade);
        ledge(u - r + .08f, u + r - .08f, sill + .07f, head - sill - .14f, .096f, cream);
        for (float a : {u - r + .19f, u + r - .19f}) {
          ledge(a - .12f, a + .12f, sill, head - sill, .19f, pale);
          ledge(a - .16f, a + .16f, head - .08f, .12f, .23f, cream);
        }
      }
      if (fine)
        for (float a = .14f; a < w - .12f; a += .21f)
          ledge(a, a + .1f, G + .61f, .105f, .185f, pale);
      // The name is set into the middle of the raised parapet.
      ledge(.22f * w, .78f * w, top - .98f, 1.2f, .1f, cream);
      ledge(.215f * w, .785f * w, top + .19f, .12f, .245f, pale);
      for (float y : {top - .8f, top - .11f}) ledge(.24f * w, .76f * w, y, .066f, .164f, pale);
      ledge(.02f, w - .02f, top - .09f, .098f, .095f, cream);
      return;
    }
    // Shallow arch with a central shield, rosettes and pendant mouldings.
    const float spring = head + .59f, frieze = top - 1.09f;
    ledge(left - .39f, right + .39f, head, .59f, .083f, shade);
    m.st = shade;
    bow(m, x, spring, right - left + .82f, .31f, .079f, .14f, 20);
    m.st = pale;
    bow(m, x, spring, right - left + .96f, .38f, .07f, .17f, 20);
    ledge(left - .41f, right + .41f, head, .09f, .24f, cream);
    ledge(.39f, w - .39f, frieze, .69f, .11f, cream);
    for (float y : {frieze, frieze + .68f}) ledge(.32f, w - .32f, y, .076f, .18f, pale);
    for (float s : {-1.f, 1.f}) {
      const float col = x + s * (right - left) * 3 / 14, post = x + s * (x - left + .24f), u = x + s * (x - .79f);
      ledge(post - .22f, post + .22f, sill, spring - sill, .15f, cream);
      m.st = pale;
      m.cyl({col, sill, .18f}, {col, head, .18f}, .166f, .14f, 10, true);
      m.cyl({u, spring - 2.25f, .12f}, {u, frieze - .15f, .12f}, .149f, .104f, 8, true);
      for (float y : {sill, head - .14f}) ledge(col - .19f, col + .19f, y, .14f, .37f, cream);
      if (!fine) continue;
      for (float y : {spring - 2.25f, frieze - .27f}) {
        m.st = cream;
        m.ball({u, y, .11f}, {.235f, .23f, .22f}, 8, 5);
      }
      for (int i = 0; i < 7; ++i) {
        m.st = shade;
        lozenge(m, post, sill + .42f + i * (spring - sill - .84f) / 6, .146f, .209f, .16f);
      }
    }
    if (!fine) return;
    const auto flower = [&](float u, float y, float r, float z) {
      disc(m, u, y, r, z, shade);
      for (int j = 0; j < 8; ++j)
        disc(m, u + .68f * r * cosf(j * PI / 4), y + .68f * r * sinf(j * PI / 4), r * .25f, z + .014f, pale, 6);
      disc(m, u, y, .31f * r, z + .02f, cream, 8);
    };
    flower(x, frieze + .37f, .298f, .13f);
    for (float s : {-1.f, 1.f}) {
      flower(x + s * 1.87f, head + .33f, .235f, .11f);
      flower(x + s * 3.73f, frieze + .37f, .247f, .13f);
      // Mirrored scrolls with paired leaves either side of the wreath.
      const auto stem = [&](float t) {
        return vec3{x + s * (.31f + t * 3.21f), frieze + .37f + .115f * sinf(3 * PI * t), .16f};
      };
      m.st = pale;
      for (int j = 0; j < 24; ++j) strip(m, stem(j / 24.f), stem((j + 1) / 24.f), {0, 0, 1}, .071f);
      for (int j = 0; j < 8; ++j)
        for (float side : {-1.f, 1.f}) {
          vec3 a = stem(.028f + .117f * j), b = a + vec3{.31f * s, side * .167f, .012f};
          vec3 c = (a + b) * .5f + vec3{0, 0, .028f}, d{0, s * .073f, 0};
          m.quad(a, c - d, b, c + d);
        }
    }
    m.st = cream;
    m.quad({x - .33f, head + .65f, .164f}, {x - .24f, head + .24f, .164f},
           {x + .24f, head + .24f, .164f}, {x + .33f, head + .65f, .164f});
    m.quad({x - .24f, head + .24f, .164f}, {x, head + .109f, .164f},
           {x + .24f, head + .24f, .164f}, {x - .24f, head + .24f, .164f});
  }
  // The small round parapet stands over the recessed doors on Albert.
  static void winksFront(MB &m, float w, float top, Finish wall, bool fine) {
    const float x = 3.4f, radius = 1.94f;
    const Finish trim = S(0x1c2024, M_METAL, .48f), green = S(0x3ccd92, M_GLOW, .48f, .68f);
    const auto rim = [&](int i, float r, float z) {
      const float a = PI * i / 24;
      return vec3{x - r * cosf(a), top + r * sinf(a), z};
    };
    for (int i = 0; i < 24; ++i) {
      const vec3 a = rim(i, radius, .02f), b = rim(i + 1, radius, .02f), dz{0, 0, -.32f};
      m.st = wall;
      m.quad({a.x, top, a.z}, {b.x, top, b.z}, b, a);
      m.quad({b.x, top, -.3f}, {a.x, top, -.3f}, a + dz, b + dz);
      m.st = trim;
      m.quad(a, b, b + dz, a + dz);
      m.quad(rim(i, radius - .12f, .04f), rim(i + 1, radius - .12f, .04f),
             rim(i + 1, radius, .04f), rim(i, radius, .04f));
      m.st = green;
      m.quad(rim(i, radius - .15f, .06f), rim(i + 1, radius - .15f, .06f),
             rim(i + 1, radius - .12f, .06f), rim(i, radius - .12f, .06f));
    }
    for (int i : {0, 1}) {
      const float l = i ? x + radius : 0, r = i ? w : x - radius;
      m.st = trim;
      m.bbox({l, top - .15f, -.32f}, {r, top + .02f, .082f}, 0);
      m.st = green;
      flatWall(m, l, r, top - .11f, top - .078f, .09f);
    }
    const float y = top - .51f;
    m.st = trim;
    m.bbox({x - 1.93f, y - .75f, 0}, {x + 1.93f, y + .7f, .29f}, 16);
    shopName(m, "Winks", 10, x - .41f, y, .32f, 2.51f, .84f, 0xf6f4ec, .44f, false);
    const float eye = x + 1.33f;
    const Finish red = S(0xec3934, M_GLOW, .53f, .49f);
    disc(m, eye, y, .096f, .326f, red, 14);
    if (!fine) return;
    m.st = red;
    for (int side : {-1, 1}) {
      const auto lid = [&](int i) {
        const float a = i * PI / 8;
        return vec3{eye - .32f * cosf(a), y + side * .19f * sinf(a), .33f};
      };
      for (int i = 0; i < 8; ++i) m.cyl(lid(i), lid(i + 1), .025f, .025f, 6);
    }
    for (int i = -1; i <= 1; ++i)
      m.cyl({eye + i * .13f, y + .24f, .33f}, {eye + i * .18f, y + .42f, .33f}, .033f, .033f, 6);
  }
  // Sidetrack on Wortley Road. The coloured panels follow the siding, with
  // a small balloon above them in the shallow peak.
  static void sidetrackFront(MB &m, float w, float top, Finish wall, bool fine) {
    const float c = w * .5f, rise = .61f, y = 2.61f, h = 1.37f;
    const Finish edge = S(0x807560, M_METAL, .65f), ink = S(0xececea, M_PLAIN, .66f);
    m.st = wall;
    m.quad({0, top, .024f}, {w, top, .024f}, {c, top + rise, .024f}, {c, top + rise, .024f});
    m.quad({w, top, -.29f}, {0, top, -.29f}, {c, top + rise, -.29f}, {c, top + rise, -.29f});
    for (float x : {0.f, c}) {
      const float a = x == 0 ? top : top + rise, b = x == 0 ? top + rise : top;
      m.st = edge;
      m.quad({x, a, .07f}, {x + c, b, .07f}, {x + c, b, -.31f}, {x, a, -.31f});
      m.quad({x, a - .073f, .07f}, {x + c, b - .073f, .07f}, {x + c, b, .07f}, {x, a, .07f});
    }
    m.st = ink;
    m.bbox({0, y, -.02f}, {w, y + h, .10f}, 16);
    const auto panel = [&](float a, float b, float d, float e, unsigned colour) {
      m.st = S(colour, M_PLAIN, .78f);
      m.quad({w * a, y, .112f}, {w * b, y, .112f}, {w * d, y + h, .112f}, {w * e, y + h, .112f});
    };
    panel(0, .198f, .174f, 0, 0xe2704f);
    panel(.201f, .752f, .676f, .177f, 0x078898);
    panel(.755f, .844f, .875f, .679f, 0x433f68);
    panel(.847f, 1, 1, .878f, 0xaaaad2);
    shopName(m, "SIDETRACK", 2, c, y + .81f, .13f, w * .31f, .51f, 0xf6f6ef, .02f, false);
    const Type &font = tType[9];
    const float size = std::min(.248f, .222f * w / std::max(.1f, typeW(font, "A WORTLEY CAFE", 1)));
    typeSet(m, font, "A WORTLEY CAFE", c, y + .44f, .13f, size, 0xf6f6ef, .02f);
    if (!fine) return;
    const float accent = c + .5f * (typeW(font, "A WORTLEY CAFE", size) - typeW(font, "E", size));
    m.st = ink;
    strip(m, {accent - .01f, y + .52f, .14f}, {accent + .026f, y + .56f, .14f}, {0, 0, 1}, .01f);
    m.st = S(0x26374d, M_METAL, .36f);
    for (float a : {-1.f, 0.f, 1.f})
      m.cyl({c + a * .093f, y + h + .08f, .15f}, {c, y + h + .31f, .15f}, .018f, .018f, 6);
    m.st = S(0x687785, M_METAL, .24f);
    m.ball({c, y + h + .567f, .12f}, {.338f, .422f, .063f}, 20, 12);
  }
  // Mandala Book Shop, Central Avenue. The entrance is set back two
  // metres from the right wing. Its ordinary shop plan supplies the door.
  void mandalaWall(MB m, const TownLook &k, float w, float top, float base, bool entry, bool fine) {
    const Finish cream = S(0xefe6d3, M_WOOD, .76f), stone = S(0xb09c80, M_STONE, .87f),
                 glass = S(0x404240, M_METAL, .31f), slate = S(k.ink("roof", 0x514d47), M_ROOF, .82f);
    m.st = townMat(k, k.ink("wall", 0x804438), "brick");
    flatWall(m, 0, w, entry ? k.num("G", 4.1f) : 0, top);
    const auto sash = [&](float x, float y, float z, float half, float height) {
      m.st = cream;
      m.box({x, y, z + .032f}, {half + .048f, height + .048f, .049f});
      m.st = glass;
      flatWall(m, x - half, x + half, y - height, y + height, z + .088f);
      m.st = cream;
      m.box({x, y + .25f * height, z + .102f}, {half, .026f, .021f});
      m.st = stone;
      m.box({x, y - height - .08f, z + .051f}, {half + .143f, .051f, .092f});
      m.box({x, y + height + .165f, z + .042f}, {half + .132f, .127f, .049f});
    };
    m.st = cream;
    m.box({w * .5f, top - .17f, .105f}, {w * .5f + .145f, .155f, .233f});
    if (w > 2.4f) {
      const int n = entry ? 2 : std::max(1, (int)roundf(w / 3));
      for (int i = 0; i < n; ++i) {
        const float x = (i + .5f) * w / n;
        sash(x, top - 1.65f, 0, .409f, .918f);
        if (!entry) sash(x, 2.43f, 0, .479f, .931f);
      }
    }
    if (!entry) return;
    const float c = w * .5f, deck = k.num("deck", .86f);
    homeRoof(m.X, 0, 10.12f, -11.03f, .035f, top, 3.57f, .333f, 2, slate, cream, 0x374539, fine);
    homeRoof(m.X, 1.17f, 8.23f, -14.7f, -6.14f, top, 2.57f, .29f, 2, slate, cream, 0x374539, fine);
    homeRoof(m.X, 3.59f, 10.14f, -3.62f, 2.076f, top, 2.81f, .31f, 0, slate, cream, 0x374539, fine);
    homeRoof(m.X, -.035f, w + .05f, -4.29f, .103f, top, 2.17f, .19f, 1, slate, cream, 0x374539, fine);
    for (float s : {-1.f, 1.f}) sash(c + s * .278f, top + .646f, .121f, .221f, .396f);
    m.st = cream;
    for (float s : {-1.f, 1.f})
      strut(m, {c + s * (c + .19f), top - .156f, .265f}, {c, top + 2.19f, .265f}, .134f, .126f, true);

    const float a = c - 1.037f, b = c + 1.037f, end = 6.87f, d = 4.01f;
    m.st = S(0x574e45, M_WOOD, .85f);
    const auto slab = [&](vec3 lo, vec3 hi) {
      m.bbox(lo, hi);
      if (fine) hold(m, lo, hi, SF_WOOD, false);
    };
    slab({a - .108f, -.37f, 0}, {w, deck, d});
    slab({w, -.37f, 2.052f}, {end, deck, d});
    m.st = S(0xa09786, M_STONE, .86f);
    const vec2 foot = porchSteps(m, base, fine, c, 1.04f, d, deck);
    m.st = cream;
    m.box({(a + end) * .5f, 3.789f, 3.127f}, {(end - a) * .5f + .254f, .131f, 1.121f});
    m.box({(a + w) * .5f, 3.789f, 1.0f}, {(w - a) * .5f + .254f, .131f, 1.013f});
    homeRoof(m.X, a - .18f, end + .18f, 2.05f, d + .18f, 3.924f, .392f, .12f, 2, slate, cream, 0x354e3a, fine);
    ridge(m.X * mYaw(.5f * PI), 0, d + .316f, -c, 1.272f, 3.935f, .464f, slate, cream, .11f);
    m.st = cream;
    for (float s : {-1.f, 1.f})
      strut(m, {c + s * 1.341f, 3.941f, d + .376f}, {c, 4.416f, d + .376f}, .096f, .091f, true);
    for (vec2 p : {vec2{a,.22f}, vec2{a,d-.13f}, vec2{b,d-.13f}, vec2{end-.127f,d-.13f}, vec2{end-.127f,2.19f}}) {
      m.st = cream;
      m.box({p.x, 2.26f, p.y}, {.083f, 1.403f, .083f});
      if (fine) {
        for (float y : {deck + .093f, 3.53f, 3.61f}) m.box({p.x,y,p.y}, {.136f,.05f,.136f});
        hold(m, {p.x-.085f,deck,p.y-.085f}, {p.x+.085f,3.66f,p.y+.085f}, SF_WOOD, false);
      }
    }
    auto banister = [&](vec3 l, vec3 r) {
      const vec3 high{0,.907f,0}, low{0,.096f,0};
      m.st = cream;
      strut(m, l + high, r + high, .103f, .085f);
      strut(m, l + low, r + low, .074f, .064f);
      if (!fine) return;
      const int n = (int)(len(r-l) / .136f);
      for (int i = 1; i < n; ++i) {
        const vec3 p = lerp(l,r,float(i)/n);
        strut(m, p + low, p + high, .043f, .047f);
      }
      hold(m, {l.x-.05f,r.y,l.z-.05f}, {r.x+.05f,l.y+.93f,r.z+.05f}, SF_WOOD, false);
    };
    banister({a,deck,0}, {a,deck,d-.13f});
    banister({b,deck,d-.13f}, {end-.127f,deck,d-.13f});
    banister({end-.127f,deck,2.09f}, {end-.127f,deck,d-.13f});
    if (foot.x > d) for (float x : {a,b}) {
      banister({x,deck,d-.13f}, {x,foot.y,foot.x-.148f});
      m.box({x,foot.y+.459f,foot.x-.148f}, {.07f,.463f,.07f});
      m.ball({x,foot.y+1.014f,foot.x-.148f}, {.088f,.088f,.088f}, 8, 5);
    }
    if (fine) {
      // White lattice below the railing.
      for (float x = b; x < end; x += .181f) for (float s : {-1.f,1.f}) {
        const float h = std::min(.705f, s < 0 ? x-b : end-x);
        if (h > .03f) strut(m, {x,.031f,d+.031f}, {x+s*h,.031f+h,d+.031f}, .034f,.039f);
      }
      m.box({(end+b)*.5f,deck-.048f,d+.039f}, {(end-b)*.5f,.073f,.06f});
    }
    auto board = [&](MB face, float half) {
      face.st = S(0x66564a, M_WOOD, .78f);
      for (float x : {-.74f*half,.74f*half}) face.box({x,.39f,0}, {.014f,.102f,.014f});
      face.box({}, {half,.326f,.052f});
      face.st = S(0xefe6ce, M_PLAIN, .75f, .071f);
      flatWall(face, -half+.028f, half-.028f, -.296f,.296f,.061f);
      for (int i = 0; i < 2; ++i)
        shopName(face, i ? "BOOK SHOP" : "MANDALA", 10, 0, i ? -.122f : .122f, .078f,
                 half * 1.82f, .187f, 0x602f24, .047f, false);
    };
    board(on(m.X, {4.47f,3.19f,d-.014f}, {0,0,1}), .909f);
    board(on(m.X, {end,3.19f,3.03f}, {1,0,0}), .754f);
  }
  // 175 Wortley Road. The shop plan supplies the red door and the dining room.
  // The name is out by the garden, on a board read along the street.
  void sagiPorch(MB m, const TownLook &k, float w, float top, float base, bool fine) {
    const Finish brick = townMat(k, k.ink("wall", 0xa45740), "brick"),
                 black = S(0x262429, M_WOOD, .8f), slate = S(0x353438, M_ROOF, .81f);
    const float c = w * .5f, deck = k.num("deck", .68f), d = 2.31f;
    m.st = brick;
    flatWall(m, 0, w, k.num("G", 3.59f), top);
    homeRoof(m.X, 0, w, -10.94f, .036f, top, 2.43f, .236f, 1, slate, brick, 0x242426, fine);
    homeRoof(m.X, -1.78f, .96f, -7.24f, -3.08f, top, .78f, .135f, 2, slate, brick, 0x242426, fine);
    m.st = black;
    for (float s : {-1.f, 1.f})
      strut(m, {c + s * (c + .25f), top - .21f, .249f}, {c, top + 2.44f, .249f}, .162f, .133f, true);
    m.box({c,top + .025f,.092f}, {.624f,.896f,.082f});
    m.st = S(0x4b5357, M_METAL, .31f);
    flatWall(m, c - .56f, c + .56f, top - .81f, top + .86f, .182f);
    m.st = S(0xbdbeb3, M_WOOD, .68f);
    m.box({c,top + .27f,.212f}, {.56f,.024f,.024f});
    m.st = black;
    m.box({c,top - .892f,.147f}, {.695f,.05f,.093f});
    if (fine) {
      m.box({c,top + 1.56f,.21f}, {1.18f,.05f,.047f});
      for (int i = -4; i <= 4; ++i)
        strut(m,{c,top + 2.38f,.21f},{c + i * .272f,top + 1.56f,.21f},.046f,.054f);
    }
    // The right end of the veranda has its own little gable over the steps.
    const float door = w - k.num("pier", .36f) - .62f, left = door - .902f, right = door + .902f;
    m.st = black;
    m.bbox({0,-.36f,0},{w,deck,d});
    hold(m,{0,-.36f,0},{w,deck,d},SF_WOOD,false);
    m.box({c,3.47f,1.2f}, {c + .15f,.136f,1.29f});
    hold(m,{-.15f,3.334f,-.09f},{w + .15f,3.606f,2.49f},SF_WOOD,false);
    homeRoof(m.X, 0, w, -.04f, d + .04f, 3.626f, .35f, .126f, 2, slate, black, 0x242426, fine);
    homeRoof(m.X, left - .04f, right + .04f, 1.05f, d + .17f, 3.63f, .68f, .116f, 1, slate, black, 0x242426, fine);
    for (float x : {.124f, left * .5f, left, right}) {
      m.box({x,(deck + 3.37f) * .5f,d - .108f},{.077f,(3.37f - deck) * .5f,.078f});
      hold(m,{x - .077f,deck,d - .186f},{x + .077f,3.37f,d - .03f},SF_WOOD,false);
    }
    const vec2 foot = porchSteps(m, base, fine, door, .902f, d, deck);
    const auto rail = [&](vec3 a, vec3 b) {
      const vec3 rise{0,.97f,0}, low{0,.12f,0};
      strut(m, a + rise, b + rise, .092f,.097f);
      strut(m, a + low, b + low, .07f,.075f);
      if (!fine) return;
      int n = std::max(1, (int)roundf(len(b - a) / .154f));
      for (int i = 1; i < n; ++i) {
        const vec3 p = lerp(a,b,(float)i / n);
        strut(m, p + low, p + rise, .046f,.044f);
      }
      hold(m, a - vec3{.045f,a.y - b.y,.045f}, b + vec3{.045f,.98f + a.y - b.y,.045f}, SF_WOOD, false);
    };
    rail({.124f,deck,d - .108f}, {left,deck,d - .108f});
    for (float x : {.124f,right}) rail({x,deck,.09f}, {x,deck,d - .108f});
    if (foot.x > d) for (float x : {left,right}) {
      rail({x,deck,d - .108f}, {x,foot.y,foot.x - .15f});
      m.box({x,foot.y + .516f,foot.x - .15f}, {.073f,.567f,.073f});
    }

    const auto grade = [&](float x, float z) { return gTown.lift(xform(m.X,{x,0,z})) - base + .025f; };
    const auto point = [&](float x, float z) { return vec3{x,grade(x,z),z}; };
    m.st = S(0x5d5754, M_ROOF, .92f);
    for (int j = 0; j < 12; ++j) {
      float a = d + j, b = a + 1;
      m.quad(point(0,a), point(0,b), point(w,b), point(w,a));
    }
    if (fine) {
      Rng rng(175);
      for (float x : {.53f, left - .48f}) homePot(m, {x,deck,1.75f}, .281f, rng, homeTime(gEnv.day));
      for (float z : {4.34f,7.42f,10.5f}) {
        MB table = m;
        table.X = m.X * mTrans(point(2.05f,z)) * mYaw(PI * .5f);
        picnicBoards(table);
        hold(table, {-1,0,-.37f}, {1,.76f,.37f}, SF_WOOD);
        for (float v : {-.72f,.72f}) hold(table, {-1,0,v - .14f}, {1,.46f,v + .14f}, SF_WOOD);
      }
    }
    const vec3 garden = point(.83f,12.85f);
    MB sign = on(m.X, garden, {1,0,0});
    sign.st = black;
    for (float x : {-.539f,.539f}) sign.box({x,.907f,0},{.066f,1.006f,.067f});
    for (float y : {.54f,1.68f}) sign.box({0,y,0},{.792f,.062f,.077f});
    sign.st = S(0x22252e, M_PLAIN, .74f);
    sign.box({0,1.11f,0},{.49f,.523f,.039f});
    hold(sign, {-.61f,0,-.068f},{.61f,1.91f,.068f},SF_WOOD,false);
    for (float s : {-1.f,1.f}) {
      MB panel = on(sign.X, {0,1.11f,0}, {0,0,s});
      // Red script on the garden board. Draw the entire loop below the g.
      panel.st = S(0xde3b2d, M_PLAIN, .64f, .034f);
      const auto pen = [&](vec2 a, vec2 b, vec2 c, float width) {
        vec3 prev{a.x, a.y, .052f};
        const int count = fine ? 12 : 5;
        for (int i = 1; i <= count; ++i) {
          const float t = (float)i / count, s = 1 - t;
          const vec2 p = a * (s*s) + b * (2*s*t) + c * (t*t);
          const vec3 end{p.x, p.y, .052f};
          strip(panel, prev, end, {0,0,1}, width);
          prev = end;
        }
      };
      pen({-.192f,.142f},{-.168f,.273f},{-.302f,.174f},.018f);
      pen({-.302f,.174f},{-.369f,.116f},{-.262f,.047f},.029f);
      pen({-.262f,.047f},{-.139f,-.061f},{-.294f,-.099f},.027f);
      pen({-.294f,-.099f},{-.410f,-.126f},{-.382f,-.003f},.019f);
      for (float x : {-.073f,.146f}) {
        pen({x+.05f,.085f},{x-.058f,.182f},{x-.09f,-.012f},.019f);
        pen({x-.09f,-.012f},{x-.094f,-.163f},{x+.042f,.018f},.026f);
        pen({x+.054f,.123f},{x+.04f,.019f},{x+.034f,-.057f},.023f);
      }
      pen({-.039f,-.057f},{-.032f,-.108f},{.023f,-.029f},.018f);
      pen({.180f,-.057f},{.271f,-.195f},{.081f,-.264f},.027f);
      pen({.081f,-.264f},{-.085f,-.283f},{.042f,-.143f},.018f);
      pen({.226f,.085f},{.274f,.125f},{.319f,.121f},.016f);
      pen({.319f,.121f},{.222f,-.166f},{.374f,-.017f},.024f);
      disc(panel,.329f,.18f,.023f,.052f,panel.st,10);
      if (!fine) continue;
      panel.st = S(0xddd6c3,M_PLAIN,.75f);
      for (vec2 p : {vec2{-.37f,.294f},vec2{-.299f,.39f},vec2{-.15f,.271f},vec2{.23f,.32f},vec2{.34f,-.379f},vec2{-.25f,-.246f}})
        lozenge(panel,p.x,p.y,.009f,.014f,.05f);
    }
    if (fine) {
      Rng rng(28);
      for (int i = 0; i < 6; ++i) leaves(m, point(.21f + (i % 2) * .21f,11.84f + .37f * i),.38f,false,rng);
    }
  }
  // London Mechanics Institute, Dundas Street. The two pairs of dormers
  // flank a projecting stair tower with a separate, curved mansard.
  static void instituteFront(MB m, float w, float G, float top, float total, Finish brick, bool fine) {
    const Finish limestone = S(0xbab2a3, M_STONE, .82f), ashlar = S(0x948982, M_STONE, .86f),
                 oak = S(0x935735, M_WOOD, .68f), slate = S(0x43404a, M_ROOF, .74f),
                 sash = S(0x304d4e, M_WOOD, .55f), pane = S(0x415565, M_METAL, .18f);
    const float c = w * .5f, t = .124f * w, F = (top - G) * .5f, crown = top + 4.82f;
    auto cornice = [&](float x, float y, float r, float z) {
      m.st = ashlar;
      m.box({x, y - .2f, z}, {r, .18f, .16f});
      m.st = limestone;
      m.box({x, y, z}, {r + .08f, .072f, .25f});
      if (fine) {
        const int n = (int)(r * 2.7f);
        for (int i = 0; i <= n; ++i)
          m.box({x - r + .2f + (2 * r - .4f) * i / n, y - .33f, z + .09f}, {.075f, .25f, .12f});
      }
    };
    auto peak = [&](float x, float y, float r, float z, float h) {
      const vec3 left{x - r, y, z}, right{x + r, y, z}, p{x, y + h, z};
      m.st = limestone;
      m.quad(left, right, p, p);
      m.st = oak;
      strut(m, left, p, .14f, .24f);
      strut(m, p, right, .14f, .24f);
      if (!fine) return;
      m.st = ashlar;
      m.box(p, {.094f, .18f, .15f});
      m.st = slate;
      m.box(p + vec3{0,.14f,0}, {.067f, .12f, .092f});
    };
    auto light = [&](float x, float y, float r, float h, float z, bool archTop) {
      const float head = y + h;
      if (archTop) {
        arch(m, x, y, 2*r+.21f, h+.12f, z+.04f, ashlar, false, 8);
        arch(m, x, y, 2*r, h, z+.06f, sash, false, 8);
        arch(m, x, y+.05f, 2*r-.12f, h-.12f, z+.08f, pane, false, 8);
      } else {
        m.st = sash;
        flatWall(m, x-r, x+r, y, head, z+.06f);
        m.st = pane;
        flatWall(m, x-r+.06f, x+r-.06f, y+.05f, head-.06f, z+.08f);
      }
      m.st = limestone;
      m.box({x,y-.06f,z+.05f},{r+.14f,.065f,.15f});
      if (!fine) return;
      m.st = sash;
      m.box({x,y+h*.56f,z+.097f},{r,.036f,.022f});
      for (float d : {-1.f,1.f}) {
        m.st = ashlar;
        m.box({x+d*r,head-.29f,z+.08f},{.087f,.14f,.087f});
        m.st = limestone;
        m.box({x+d*r,head-.16f,z+.1f},{.123f,.049f,.1f});
      }
    };
    m.st = brick;
    flatWall(m,0,w,G,top,.032f);
    m.bbox({c-t,G,-3.8f},{c+t,crown,.39f});
    cornice(c,G,c-.1f,.16f);
    cornice(c,G+.1f,t+.12f,.48f);
    m.st = limestone;
    m.box({c,G+F,.065f},{c-.12f,.083f,.12f});
    m.box({c,G+F,.41f},{t,.18f,.09f});
    for (float d : {-1.f,1.f}) {
      for (float x : {c+d*(t-.23f), c+d*(c-.32f)}) {
        const bool inner = fabsf(x-c)<t;
        const float z = inner ? .5f : .14f;
        m.st = brick;
        m.box({x,(G+top)*.5f,z-.08f},{.28f,(top-G)*.5f,.145f});
        m.st = limestone;
        for (float y : {G+.24f,G+F,top-.42f})
          m.box({x,y,z},{.36f,.21f,.15f});
        if (inner) {
          m.st = ashlar;
          for (int i=0;i<8;++i)
            m.box({x,(i+.5f)*G/8,.09f},{.39f,G/16-.011f,.135f});
        }
      }
      const float mid = c+d*(c+t)*.5f, r = (c-t)*.5f;
      cornice(mid,top,r-.09f,.16f);
      const float a = mid-r+.03f, b = mid+r-.03f, y = top+3.3f;
      m.st = slate;
      m.quad({a,top,.16f},{b,top,.16f},{b,y,-.72f},{a,y,-.72f});
      m.quad({a,y,-.72f},{b,y,-.72f},{b,total,-3.1f},{a,total,-3.1f});
      for (float x : {a,b}) {
        const vec3 p{x,top,.16f},q{x,y,-.72f},u{x,total,-3.1f},v{x,total,.16f};
        m.quad(p,q,u,v);
        m.quad(v,u,q,p);
      }
      for (float s : {-1.f,1.f}) {
        const float x = mid+s*r*.398f;
        for (int i=0;i<2;++i) {
          const float sill = G+F*i+.38f;
          light(x,sill,.68f,F-.99f,.04f,i==1);
          peak(x,sill+F-.96f,1.08f,.24f,i ? .28f : .53f);
        }
        m.st = limestone;
        m.bbox({x-.88f,top,-.65f},{x+.88f,top+2.59f,.21f});
        light(x,top+.2f,.68f,2.34f,.22f,true);
        peak(x,top+2.56f,1.13f,.36f,.48f);
      }
      for (int i=0;i<3;++i) {
        const float x = c+d*.45f, y0 = i==2 ? top+.23f : G+i*F+.4f;
        light(x,y0,.399f,i==2 ? 2.41f : F-.95f,.4f,i>0);
      }
    }
    peak(c,G+2*F-.53f,1.26f,.61f,.43f);
    peak(c,top+2.74f,1.26f,.61f,.41f);
    cornice(c,crown-.58f,t,.53f);
    peak(c,crown-.52f,t+.29f,.72f,.79f);
    // The little opening above the pediment is a window.
    m.st = slate;
    for (int i=0;i<6;++i) {
      auto edge = [&](int j, int n) {
        const float a = j*PI/12, r = t*(.44f+.56f*cosf(a));
        return vec3{c+((n==0 || n==3) ? -r : r),crown-.5f+2.56f*sinf(a),-1.81f+(n<2 ? r : -r)};
      };
      for (int n=0;n<4;++n)
        m.quad(edge(i,n),edge(i,(n+1)%4),edge(i+1,(n+1)%4),edge(i+1,n));
    }
    m.box({c,crown+2.07f,-1.81f},{t*.46f,.08f,t*.46f});
    m.st = limestone;
    m.box({c,crown+1.21f,-.03f},{.51f,.58f,.5f});
    arch(m,c,crown+.72f,.62f,.97f,.49f,pane,false,9);
    peak(c,crown+1.76f,.65f,.53f,.31f);
  }
  // Grafton's on Carling. Five lights under one stone head, with narrower end panes.
  static void lazerFront(MB m, const TownLook &k, float w, float G, float top, bool fine) {
    const float a = w * .16f, b = w - a, y = G + 1.76f;
    if (fine) {
      flatWall(m, 0, a, G, y, .02f);
      flatWall(m, b, w, G, y, .02f);
      flatWall(m, 0, w, y, top, .02f);
    }
    m.st = S(k.ink("cor", 0xa38e70), M_STONE, .82f);
    m.bbox({.01f, top, -.33f}, {w - .01f, top + .09f, .1f});
    m.st = S(k.ink("trim", 0xb59b74), M_STONE, .79f);
    for (float x : {a - .23f, b}) m.bbox({x, G, -.15f}, {x + .23f, y, .074f}, 16);
    m.bbox({a - .23f, y, -.15f}, {b + .23f, y + .25f, .09f}, 16);
    const float z = fine ? -.13f : .048f;
    const Finish red = S(k.ink("frame", 0x95222c), M_METAL, .56f);
    m.st = red;
    m.bbox({a, G, z}, {b, G + .09f, .095f}, 16);
    m.bbox({a, y - .09f, z}, {b, y, z + .08f}, 16);
    m.bbox({a, G + 1.04f, z}, {b, G + 1.14f, z + .11f}, 16);
    const float bars[] = {a, a + .155f * (b - a), a + .385f * (b - a), b - .385f * (b - a), b - .155f * (b - a), b};
    for (int i = 0; i <= 5; i++) {
      const float x = bars[i];
      m.st = red;
      m.bbox({x - .064f, G, z}, {x + .064f, y, z + .14f}, 16);
      if (i == 5) break;
      const float r = bars[i + 1], u = (i + 1) * 3.1f + .48f;
      if (i == 0 || i == 4) m.bbox({x, G + .51f, z}, {r, G + .61f, z + .11f}, 16);
      m.st = S(0xa397a1, M_WINDOW, .15f);
      m.quadUV({x, G, z}, {r, G, z}, {r, y, z}, {x, y, z}, {u, .67f, u + r - x, .67f + y - G});
    }
    // The new triangle takes the place of the old letters above the windows.
    const float h = k.num("sh", 1.86f), base = k.num("sy", y + .37f), half = .75f * h;
    m.st = S(0x181721, M_METAL, .5f);
    m.box({w * .5f, base + h * .5f, .081f}, {half + .034f, h * .5f + .034f, .094f});
    decal(m, {w * .5f - half, base, .182f}, {2 * half, 0, 0}, {0, h, 0}, k.sign, .17f, {.76f, .78f, .84f});
  }
  void knownFront(MB &m, const TownLook &k, float w, float G, float total, int seed, bool fine, vec2 joint = {}) {
    const Finish wall = townMat(k, k.ink("wall", 0xb8a884), "brick");
    const std::string corn = k.get("corn", "bracket");
    const unsigned cor = k.ink("cor", 0x3c3632);
    const float top = total + k.num("up", corn == "none" ? .5f : .9f), head = k.num("head", 0);
    m.st = wall;
    // Close the two centimetre step between the upper wall and the storefront.
    if (k.is("gcor", "none")) m.quad({0, G, 0}, {w, G, 0}, {w, G, .02f}, {0, G, .02f});
    if (!fine) flatWall(m, 0, w, G, top, .02f);
    m.quad({w, total, -.3f}, {0, total, -.3f}, {0, top, -.3f}, {w, top, -.3f});
    m.quad({0, top, .02f}, {w, top, .02f}, {w, top, -.3f}, {0, top, -.3f});
    for (float s : {.02f, w - .02f}) m.quad({s, total, -.3f}, {s, total, .02f}, {s, top, .02f}, {s, top, -.3f}), m.quad({s, total, .02f}, {s, total, -.3f}, {s, top, -.3f}, {s, top, .02f});
    if (k.is("mark", "lazer") && w > 5 && top > G + 2)
      return lazerFront(m, k, w, G, top, fine);
    if (k.has("institute") && w > 15 && top > G + 7)
      return instituteFront(m, w, G, top, total, wall, fine);
    const bool carved = k.has("stonework") && w > 8.4f && top > G + 5.6f;
    if (carved) {
      if (fine) flatWall(m, 0, w, G, top, .02f);
      dundasStone(m, k, w, G, top, fine);
      if (k.is("stonework", "bowles")) return;
    }
    struct Row {
      std::string first;
      int second;
      std::vector<int> part;  // windows in each group
    };
    std::vector<Row> rows;
    for (const char *p = carved ? "" : k.get("rows", "flat:3,flat:3"); *p;) {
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
        // A narrow bricked-in arch takes the centre window's place.
        if (n == 3 && i == 1 && k.has("blindarch")) {
          const float x = w * .5f, b = y + (F - high) * .52f, t = b + high - .36f;
          m.st = S(k.ink("blindarch", 0x988064), M_BRICK, .89f);
          flatWall(m, x - .31f, x + .31f, b, t, .045f);
          arch(m, x, t, .62f, .31f, .046f, m.st, false, 8);
          m.st = S(k.ink("capc", 0xdecfae), M_STONE, .8f);
          bow(m, x, t, .62f, .31f, .145f, .1f);
          m.box({x, b, .09f}, {.41f, .065f, .085f});
          continue;
        }
        const float width = n == 3 && i == 1 ? clampf(k.num("centreww", wide), .3f, wide) : wide;
        win.push_back({(int)r, i, edge + (i + .5f + (gap > 0 ? g * gap : 0)) * pitch, y + (F - high) * .52f, width, high, kind == "arch"});
        knownWindow(m, kind, win.back().x, win.back().y, width, high, k, (seed * 13 + (int)r * 31 + i) % 600, fine, (int)r);
      }
    }
    if (fine && !carved) m.st = wall, piercedWall(m, 0, w, G, top, .02f, win, win.empty() ? 0 : win[0].w > 1.7f && !win[0].arch ? reveal("wide") : reveal("flat"), corn == "none" ? .55f : .4f);
    if (!carved && k.has("panel")) {
      const float y = total - std::max(head, .9f) + .1f, e = std::min(1.2f, w * .16f);
      m.st = S(k.ink("panel", 0), M_STONE, .8f, 0, .5f);
      m.bbox({e, y, 0}, {w - e, top - .55f, .08f}, 16);
    }
    if (pil > 0) {
      m.st = S(k.ink("pil", 0), k.is("mat", "stone") ? M_STONE : M_BRICK, .85f, 0, .5f);
      for (float x : {0.f, w - pil}) m.bbox({x + .02f, G, 0}, {x + pil - .02f, top - .3f, .14f}, 16 | 4);
    }
    if (!carved) frontParts(m, k, w, G, total, top, win, fine);
    if (float d = k.num("crossroof", 0); d > 0)
      ridge(m.X, 0, w, -.5f * d, .5f * d, top - .08f, k.num("tall", 2), S(k.ink("roof", 0x474649), M_ROOF, .9f), wall, .13f);
    if (w > 5 && k.has("oriel")) {  // a hanging corner bay, with a pointed metal cap
      const float x = w * k.num("oriel", 0), high = top + 2.55f;
      const Finish metal = S(k.ink("orielcol", 0x313539), M_PLAIN, .55f);
      m.st = metal;
      m.cyl({x, G, 0}, {x, high, 0}, 1.13f, 1.13f, 8, true);
      for (float y : {G, top - .65f, high - .19f}) m.cyl({x, y, 0}, {x, y + .19f, 0}, 1.24f, 1.24f, 8, true);
      m.st = S(k.ink("roof", 0x663c2b), M_METAL, .6f);
      m.cyl({x, high, 0}, {x, high + 1.94f, 0}, 1.49f, .06f, 8, true);
      if (fine)
        for (int i = 0; i < 4; i++) {
          const float a = (i + .5f) * PI / 4;
          MB q = m;
          q.X = m.X * mTrans({x, 0, 0}) * mYaw(a - PI * .5f);
          for (float y : {G + .67f, top - .12f}) {
            q.st = S(0x74828a, M_PLAIN, .23f);
            flatWall(q, -.32f, .32f, y, y + 1.96f, 1.07f);
            q.st = metal;
            flatWall(q, -.34f, .34f, y + 1.23f, y + 1.29f, 1.1f);
          }
        }
    }
    if (corn == "saffron" && w > 5) {
      // The dark bronze square on Richmond hangs below the white fascia.
      m.st = S(0x412d2d, M_METAL, .46f);
      const float x = w * .825f, y = 3.03f, r = .83f;
      m.quad({x - r, y, .23f}, {x, y - r, .23f}, {x + r, y, .23f}, {x, y + r, .23f});
      m.st = S(0x979291, M_METAL, .53f);
      for (float a : {-1.f, 1.f}) for (float b : {-1.f, 1.f})
        strip(m, {x + a * .77f, y, .25f}, {x, y + b * .77f, .25f}, {0, 0, 1}, .017f);
      if (fine) {
        // A profile in relief with waves of hair on the bronze diamond.
        const auto line = [&](vec2 a, vec2 b) {
          strip(m, {x + a.x, y + a.y, .264f}, {x + b.x, y + b.y, .264f}, {0, 0, 1}, .024f);
        };
        const vec2 outline[] = {{-.21f, .48f}, {-.24f, .27f}, {-.42f, .11f}, {-.34f, .08f},
                                {-.35f, -.05f}, {-.28f, -.16f}, {-.11f, -.17f}, {-.22f, -.44f}};
        for (int j = 1; j < 8; ++j) line(outline[j - 1], outline[j]);
        line({-.17f, .21f}, {-.06f, .17f});
        line({-.11f, -.17f}, {.08f, -.07f});
        for (int j = 0; j < 4; ++j) {
          const float start = .54f - j * .15f, end = -.56f + j * .15f;
          const auto wave = [&](int i) {
            const float t = i / 16.f;
            return vec2{.08f + j * .145f + .04f * sinf(t * 5 * PI), lerp(start, end, t)};
          };
          for (int i = 0; i < 16; ++i) line(wave(i), wave(i + 1));
        }
      }
      m.st = S(0x55555a, M_METAL, .6f);
      m.bbox({0, top - .14f, -.32f}, {w, top, .08f}, 16);
      return;
    }
    if (corn == "sidetrack" && w > 6) return sidetrackFront(m, w, top, wall, fine);
    if (corn == "winks" && w > 6) return winksFront(m, w, top, wall, fine);
    if (corn == "supper" && w > 9 && top > G + 2) return supperFront(m, w, G, top, k);
    if (corn == "brewery" && w > 13) return brewery(m, k, w, top, fine);
    // On a short parapet the junction box and bracket would cross the sign.
    if (fine && !carved && top > G + 1.5f) frontGear(m, w, G, total, top, win, (uint32_t)seed, wall.mat == M_BRICK);
    if (corn == "none") {
      m.st = boardMat(rgb(cor));
      m.bbox({.03f, top, -.33f}, {w - .03f, top + .1f, .1f}, 0);
      if (fine) m.bbox({.03f, top - .09f, 0}, {w - .03f, top, .055f}, 16);  // its edge turned down
      return;
    }
    m.st = boardMat(rgb(cor));
    if (corn == "mansard" || ((corn == "crest" || corn == "gable") && k.has("mansard"))) {
      const float h = k.num("mansard", k.num("tall", 2.3f)), lip = corn == "mansard" ? .3f : .08f;
      m.bbox({.03f, top - .3f, 0}, {w - .03f, top, .4f}, 16);
      m.st = S(k.ink("roof", 0x3a3c40), M_PLAIN, .7f);
      // At a corner both slopes end on the same diagonal.
      const auto left = [&](float y, float z) { return vec3{joint.x ? -joint.x * z : .03f, y, z}; };
      const auto right = [&](float y, float z) { return vec3{joint.y ? w + joint.y * z : w - .03f, y, z}; };
      m.quad(left(top, lip), right(top, lip), right(top + h, -.7f), left(top + h, -.7f));
      m.quad(right(total, -2), left(total, -2), left(top + h, -.7f), right(top + h, -.7f));
      for (float s : {.03f, w - .03f}) {
        if (s < w * .5f ? joint.x : joint.y) continue;
        const vec3 a{s, total, lip}, b{s, total, -2}, c{s, top + h, -.7f}, d{s, top, lip};
        m.quad(a, b, c, d), m.quad(d, c, b, a);
      }
      if (h > 1.7f && k.has("dorm")) dormers(m, k, w, top, h, seed, .65f);
      if (corn != "gable") return;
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
        m.st = boardMat(rgb(cor));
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
    if (const float head = k.num("attic", 0); corn == "gable" && head > 4 && head < w - 1) {
      const float c = w * .5f, a = c - head * .5f, b = c + head * .5f, y = top + k.num("tall", 3.5f);
      m.st = wall;
      m.bbox({a, top, -.4f}, {b, y, .02f}, 16);
      for (float z : {.02f, -.4f}) {
        const float r = z < 0 ? -w * .5f : w * .5f, t = z < 0 ? -head * .5f : head * .5f;
        m.quad({c - r, top, z}, {c - t, top, z}, {c - t, y - 1, z}, {c - t, y - 1, z});
        m.quad({c + t, top, z}, {c + r, top, z}, {c + t, y - 1, z}, {c + t, y - 1, z});
      }
      m.st = boardMat(rgb(cor));
      for (float d : {-1.f, 1.f}) strut(m, {c + d * w * .5f, top, -.18f}, {c + d * head * .5f, y - 1, -.18f}, .51f, .13f, true);
      m.bbox({a - .09f, y, -.44f}, {b + .09f, y + .13f, .11f});
      for (float x : {c - .26f * head, c + .26f * head}) {
        m.st = S(k.ink("frame", 0x292525), M_METAL, .6f);
        flatWall(m, x - .7f, x + .7f, top + .08f, y - .86f, .07f);
        m.st = S(0x39404a, M_METAL, .16f, 0, .5f);
        flatWall(m, x - .59f, x + .59f, top + .18f, y - 1, .1f);
      }
      return;
    }
    if (corn == "gable") {  // a pointed one in the middle, or the end of a pitched roof
      const float ridge = k.num("ridge", 0), r = ridge > 0 ? w * .5f : std::min(w, k.num("gablew", w * .48f)) * .5f, h = k.num("tall", 2), c = w * .5f;
      m.st = wall;
      m.quad({c - r, top, .02f}, {c + r, top, .02f}, {c, top + h, .02f}, {c, top + h, .02f});
      if (k.has("gableglass") && h > 1.6f && r > 2) {  // panes between the rafters
        m.st = S(k.ink("gableglass", 0x37434b), M_PLAIN, .18f);
        const int n = std::max(2, (int)roundf(r / 1.3f));
        for (int i = -n; i < n; i++) {
          const float a = r * .85f * i / n + .09f, b = r * .85f * (i + 1) / n - .09f;
          const auto pane = [&](float x) { return vec3{c + x, top + h * (1 - fabsf(x) / r) - .17f, .07f}; };
          m.quad({c + a, top + .06f, .07f}, {c + b, top + .06f, .07f}, pane(b), pane(a));
        }
      }
      if (k.has("fan")) {  // shell in the pediment
        const float radius = std::min(h * .4f, r * .49f);
        arch(m, c, top + .18f, 2 * radius, radius, .09f, S(0x4e423a, M_STONE, .84f), false, 10);
        m.st = S(k.ink("fan", 0xe4decd), M_STONE, .85f);
        for (int i = 0; i <= 12; i++) {
          const float t = PI * i / 12;
          strut(m, {c, top + .18f, .13f}, {c + radius * cosf(t), top + .18f + radius * sinf(t), .13f}, .07f, .09f, true);
        }
        m.st = wall;
      }
      const float back = -std::max(.3f, ridge);
      m.quad({c + r, top, back}, {c - r, top, back}, {c, top + h, back}, {c, top + h, back});
      if (ridge > 0) {
        m.st = S(k.ink("roof", 0x423d38), M_ROOF, .9f);
        for (int i = 0; i < 2; i++) {
          const vec3 a = i ? vec3{c, top + h, 0} : vec3{0, top, 0}, b = i ? vec3{w, top, 0} : vec3{c, top + h, 0};
          const vec3 z{0, 0, back}, f{0, 0, .14f};
          m.quad(a + f, b + f, b + z, a + z);
        }
      }
      m.st = boardMat(rgb(cor));
      for (float s : {-1.f, 1.f}) {
        const vec3 A{c + s * (r + .15f), top, 0}, B{c, top + h, 0}, U{0, .28f, 0}, f{0, 0, .28f}, b{0, 0, -.32f};
        const auto q = [&](vec3 a, vec3 b_, vec3 c_, vec3 d) { s < 0 ? m.quad(a, b_, c_, d) : m.quad(b_, a, d, c_); };
        q(A + f, B + f, B + f + U, A + f + U), q(A + f + U, B + f + U, B + b + U, A + b + U), q(B + b, A + b, A + b + U, B + b + U), q(B + f, A + f, A + b, B + b);
      }
      if (ridge > 0) return;
    }
    m.st = boardMat(rgb(cor));
    if (!fine) return m.bbox({.03f, top - .32f, 0}, {w - .03f, top + .06f, d}, 0);
    m.bbox({.03f, top - .32f, 0}, {w - .03f, top - .2f, d * .62f}, 0), m.bbox({.03f, top - .2f, 0}, {w - .03f, top - .04f, d * .88f}, 0), m.bbox({.03f, top - .04f, 0}, {w - .03f, top + .03f, d}, 0);  // its mouldings
    m.st = S(rgb(cor) * .8f, M_METAL, .6f);
    m.bbox({.03f, top + .03f, -.34f}, {w - .03f, top + .06f, d + .02f}, 0);
    if (corn != "bracket") return;
    Rng q(seed * 53 + 9);  // no two rows of brackets alike
    const int n = std::max(3, (int)roundf(w / q.r(.5f, 1.5f)));
    const float bw = q.r(.05f, .1f), bh = q.r(.34f, .6f), bd = d * q.r(.55f, .8f);
    const bool two = q.chance(.3f), scroll = q.chance(.7f);
    m.st = boardMat(rgb(cor));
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
