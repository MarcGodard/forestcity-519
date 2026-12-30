  // ---- the ground floor of a shop in a city pack and its sign, as a described front ("fronts", see kit_fronts.inc) or a common look ("looks") has it ----
  // Every value may be a list "a|b|c": a shop takes one by its number, so shops of one look differ. All in metres, colours as rrggbb.
  // look        name of a look that fills in what the front does not say
  // plan        from left to right, "win:3,wall:.5,door,win:2": wall win door two (a double door) adoor (under a round arch) gate (roller door). :n is how wide, windows take up what is left.
  //             A look is mirrored for every other shop, a front is not. side: the plan of the wall round the corner ("all"), else the same without doors
  // pier        wall at both ends    foot footc  height and colour under the windows, 0: glass to the ground    open  top of the openings
  // blocks      glass blocks below the window, set into the foot    awnsay  one line for every awning or one per awning separated by commas
  // top         flat arch seg point   ring       colour of stones round an arch    deep  how far the door stands back, its sides go in at a slant where there is room
  // tran mull   height of the bar across a window, 0 none; metres between upright bars    panes  small panes above the bar    leaf  door of wood in that colour, else glass
  // base gmat   colour and kind of the wall: brick painted stone plain metal wood siding    gframe  of windows and doors    gcor  ledge over the ground floor, "none" none
  // sign        any of: board letters (straight on the wall) box (lit) blade (hangs over the pavement) upright marquee none; "letters,blade"
  // sw sh sx sy how wide, how high, middle from 0 left to 1 right, height of its foot    bsay  words on the blade    bx  where the blade, upright hangs, 0..1    sz  how far letters stand off the wall
  // mlit blit   how much the face of a marquee and a blade glow at night, .1 and 0 if they do not say
  // bhang       the blade hangs on two short metal links
  // blines      smaller lines beneath the name on a rectangular hanging sign, comma separated
  // discblade   a round hanging sign, bw its diameter, colour of the rim
  // mark markc markx  round emblem of plain shapes: disc ring diamond leaf, its colour, where on the board    awn  colour, "shop" its own colours, "none"; awnings=each: one over each opening, win: over each window; stripe: its second colour
  // setback     depth of recessed window bays with paving to match the door. showcase projects the right display.
  // sidelamps   repeat wlamp round the corner. awnings=centre covers the middle of a front.
  // sideawn     continue an awning on the other walls of a corner shop
  // eave eavec  a flat canopy that far out over the whole width, its colour    raise  metres the wall goes up over the roof behind the sign (houses of one floor)
  // base wall    the colour and the bricks of the house itself; sw up to 1: a share of the width
  // A look also has kind: row plaza box big office, the building it is for; a weight for each part of town (downtown richmond_row village hamilton_road main_road);
  // shared: keys that are the same for all shops of a house. "looks_everywhere": 1 under "look" gives every shop without a front one of them
  // fascia      colour of a band over the windows up to the roof, "sign": that of the board
  // tidy        any value: no posters or neon in the windows    lamps  any value: small lamps over the board
  // More keys, for what is on the wall, the sign, the pavement: kit_parts.inc
  // Carling Street. The sloping brush letters and the two reflections in the chrome
  // are drawn in the coordinates of a 960 by 640 board, measured from the top left.
  static void paintLazerQuest(Paint &p) {
    auto g = p.g;
    CGContextSaveGState(g);
    CGContextTranslateCTM(g, 0, p.h);
    CGContextScaleCTM(g, 1, -1);
    using Paths = std::vector<std::vector<vec2>>;
    const auto draw = [&](const Paths &paths, unsigned c, float width = 0) {
      p.col(rgb(c));
      for (auto &v : paths) {
        CGContextMoveToPoint(g, v[0].x, v[0].y);
        for (size_t i = 1; i < v.size(); i++) CGContextAddLineToPoint(g, v[i].x, v[i].y);
        CGContextClosePath(g);
      }
      if (width > 0) {
        CGContextSetLineWidth(g, width);
        CGContextSetLineJoin(g, kCGLineJoinRound);
        CGContextStrokePath(g);
      } else CGContextFillPath(g);
    };
    const auto shade = [&](const Paths &paths, int top, int bottom, unsigned a, unsigned b) {
      for (int y = top; y < bottom; y += 2) {
        CGContextSaveGState(g);
        CGContextClipToRect(g, CGRectMake(0, y, p.w, 2));
        draw(paths, hex(mix3(a, b, (y + 1.f - top) / (bottom - top))));
        CGContextRestoreGState(g);
      }
    };
    p.poly(0xf6008a, {{77, 35}, {937, 287}, {218, 621}});
    const Paths triangle = {{{84, 21}, {942, 273}, {224, 609}}};
    shade(triangle, 20, 286, 0x73a4df, 0x3e2a70);
    shade(triangle, 286, 610, 0x3e2a70, 0x66519a);
    for (int y = 33; y < 609; y += 11) {
      float l = 84 + (y - 21) * 140.f / 588, r = y < 273 ? 84 + (y - 21) * 858.f / 252 : 224 + (609 - y) * 718.f / 336;
      p.fill(0x442d76, l, y, r - l, 2, .14f);
    }
    draw(triangle, 0x202056, 3);

    // The two counters in Q run the other way round.
    const Paths quest = {
        {{24, 295}, {56, 263}, {157, 263}, {188, 295}, {188, 451}, {179, 457}, {190, 482}, {56, 482}, {24, 451}},
        {{86, 310}, {86, 374}, {126, 374}, {126, 310}}, {{86, 401}, {86, 437}, {104, 437}},
        {{205, 263}, {267, 263}, {267, 437}, {300, 437}, {300, 263}, {362, 263}, {362, 451}, {331, 482}, {236, 482}, {205, 451}},
        {{378, 295}, {410, 263}, {535, 263}, {535, 310}, {440, 310}, {440, 351}, {535, 351}, {535, 397}, {440, 397}, {440, 437},
         {535, 437}, {535, 482}, {410, 482}, {378, 451}},
        {{551, 295}, {583, 263}, {677, 263}, {708, 295}, {708, 325}, {645, 325}, {645, 310}, {614, 310}, {614, 350}, {677, 350},
         {708, 381}, {708, 451}, {677, 482}, {583, 482}, {551, 451}, {551, 422}, {614, 422}, {614, 437}, {645, 437}, {645, 397},
         {583, 397}, {551, 365}},
        {{724, 263}, {882, 263}, {882, 310}, {834, 310}, {834, 482}, {772, 482}, {772, 310}, {724, 310}}};
    draw(quest, 0x0d0b3d, 12);
    draw(quest, 0x4765ab, 8);
    shade(quest, 262, 294, 0x161537, 0x525196);
    shade(quest, 294, 362, 0x525196, 0xfffaff);
    shade(quest, 362, 410, 0x24052f, 0x5a4380);
    shade(quest, 410, 462, 0x5a4380, 0xfffbff);
    shade(quest, 462, 482, 0xffffff, 0xd8d6e6);
    draw(quest, 0x8f9fce, 2);
    for (vec2 a : {vec2{24, 448}, vec2{584, 266}, vec2{833, 423}}) {
      p.disc(0xffffff, a.x, a.y, 18, 18, .09f);
      p.poly(0xfffeee, {a + vec2{0,-24}, a + vec2{3,-3}, a + vec2{19,0}, a + vec2{3,3},
                        a + vec2{0,24}, a + vec2{-3,3}, a + vec2{-19,0}, a + vec2{-3,-3}});
    }

    const Paths pink = {
        {{110, 239}, {139, 147}, {149, 144}, {163, 152}, {140, 226}, {180, 218}, {177, 236}, {119, 254}},
        {{176, 230}, {207, 173}, {217, 142}, {230, 141}, {239, 147}, {248, 180}, {273, 175}, {289, 183}, {256, 196},
         {266, 229}, {250, 235}, {237, 204}, {209, 219}, {195, 241}},
        {{223, 190}, {231, 186}, {228, 177}},
        {{372, 202}, {397, 120}, {441, 111}, {451, 125}, {418, 138}, {413, 151}, {428, 147}, {440, 158}, {405, 171},
         {399, 187}, {440, 176}, {446, 191}, {390, 211}, {383, 219}},
        {{434, 205}, {454, 134}, {440, 120}, {467, 105}, {506, 100}, {522, 103}, {532, 114}, {534, 126}, {507, 149},
         {522, 198}, {511, 203}, {489, 159}, {466, 171}, {449, 209}},
        {{475, 143}, {510, 117}, {481, 122}}};
    const Paths blue = {
        {{265, 142}, {319, 126}, {334, 85}, {354, 96}, {348, 117}, {370, 108}, {384, 125}, {340, 206}, {366, 196},
         {385, 211}, {326, 235}, {314, 271}, {293, 261}, {298, 242}, {278, 249}, {264, 233}, {306, 153}, {281, 161}, {265, 153}},
        {{305, 209}, {308, 217}, {342, 151}, {339, 141}}};
    for (auto v : {&pink, &blue}) {
      CGContextTranslateCTM(g, 2, 7);
      draw(*v, 0x101141);
      draw(*v, 0x101141, 4);
      CGContextTranslateCTM(g, -2, -7);
      if (v == &pink) shade(*v, 100, 254, 0xf0026c, 0x743475);
      else shade(*v, 84, 272, 0x319bcd, 0x497ebc);
      // Staggered halftone on the brush lettering. Leave the holes in A, R and the double Z clear.
      for (int y = 92; y < 270; y += 8)
        for (int x = 110 + (y & 8 ? 4 : 0); x < 535; x += 8) {
          bool in = false;
          for (auto &path : *v)
            for (size_t i = 0, j = path.size() - 1; i < path.size(); j = i++) {
              const vec2 a = path[i], b = path[j];
              if ((a.y > y) != (b.y > y) && x < a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y)) in = !in;
            }
          if (in) p.disc(0x1f154f, x, y, 2.1f, 2.1f, .21f);
        }
    }
    CGContextRestoreGState(g);
    p.text("VENUE & SPEAKEASY", F_COND, 47, 289, 121, 0xffffff, 406, 0, 0x181333, 3);
  }

  struct Dress {
    const TownLook *own, *set;
    uint32_t seed, block;  // of the shop, and of the house: what stands under "shared" is the same for all shops of it
    std::string get(const char *key, const char *usual = "") const {
      std::string v = own && own->has(key) ? own->get(key) : set && set->has(key) ? set->get(key) : usual;
      const int n = (int)std::count(v.begin(), v.end(), '|') + 1;
      if (n < 2) return v;
      uint32_t h = (set && ("," + std::string(set->get("shared")) + ",").find("," + std::string(key) + ",") != std::string::npos ? block : seed) * 2654435761u;
      for (const char *c = key; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u;
      size_t a = 0;
      for (int i = (h ^ h >> 15) % n; i > 0; i--) a = v.find('|', a) + 1;
      return v.substr(a, v.find('|', a) - a);
    }
    bool has(const char *key) const { return !get(key).empty(); }
    float num(const char *key, float usual) const {
      const std::string v = get(key);
      return v.empty() ? usual : (float)atof(v.c_str());
    }
    unsigned ink(const char *key, unsigned usual) const {
      const std::string v = get(key);
      return v.empty() ? usual : (unsigned)strtoul(v.c_str(), nullptr, 16);
    }
    bool part(const char *key, const char *word) const { return ("," + get(key) + ",").find("," + std::string(word) + ",") != std::string::npos; }
  };
  struct Bay_ {
    char k;  // l wall, w window, d door, t two leaves, a one under an arch, g gate
    float a, b;
    bool open() const { return k != 'l'; }
  };
  static std::vector<Bay_> groundPlan(const std::string &plan, float a, float b, bool mirror, bool doors) {
    std::vector<Bay_> o;
    float fixed = 0, flex = 0;
    for (size_t i = 0; i < plan.size();) {
      const size_t e = std::min(plan.find(',', i), plan.size()), c = std::min(plan.find(':', i), e);
      const std::string s = plan.substr(i, c - i);
      char k = s == "wall" ? 'l' : s == "door" ? 'd' : s == "two" ? 't' : s == "adoor" ? 'a' : s == "gate" ? 'g' : 'w';
      const float w = c < e ? (float)atof(plan.c_str() + c + 1) : k == 'l' ? .5f : k == 'd' ? 1.15f : k == 't' ? 2.f : k == 'a' ? 1.5f : 3.f;
      if (!doors && strchr("dta", k)) k = 'w';
      o.push_back({k, 0, std::max(.1f, w)});
      (k == 'w' ? flex : fixed) += o.back().b;
      i = e + 1;
    }
    if (mirror) std::reverse(o.begin(), o.end());
    float room = b - a - fixed, kw = flex > 0 ? room / flex : 1, kf = 1;
    if (flex > 0 && room < flex * .35f) kw = kf = (b - a) / (fixed + flex);  // too narrow for it: all of it shrinks
    if (flex <= 0) {  // no window to take up the rest: the walls do
      float walls = 0;
      for (auto &q : o) walls += q.k == 'l' ? q.b : 0;
      if (walls <= 0) kf = (b - a) / std::max(.1f, fixed);
      else if (const float r = b - a - (fixed - walls); r > walls * .3f) {
        for (auto &q : o)
          if (q.k == 'l') q.b *= r / walls;
      } else
        kf = (b - a) / fixed;
    }
    float x = a;
    for (auto &q : o) q.a = x, x += q.b * (q.k == 'w' ? kw : kf), q.b = x;
    if (!o.empty()) o.back().b = b;
    return o;
  }
  static float doorOff(const Town::Shop &s, float wall) {  // from the middle of a shop to its door, where a described front has it elsewhere
    const TownLook *k = gTown.front(s.name);
    if (!k || !k->has("plan") || !s.bays) return 0;
    const float w = wall * s.part();
    float best = 1e9f;
    for (auto &q : groundPlan(k->get("plan"), 0, w, false, true))
      if (const float c = (q.a + q.b - w) * .5f; strchr("dta", q.k) && fabsf(c) < fabsf(best)) best = c;
    return best < 1e8f ? best : 0;
  }
  static float light(unsigned c) { return dot(rgb(c), vec3{.3f, .59f, .11f}); }
  // Of an ordinary shop: the board as the look has it, unless it is one of a chain; letters that can be read on it.
  Fascia wornLook(Fascia s, bool chain) const {
    if (worn.own) return s;
    if (!chain && worn.has("bg")) {
      const bool fits = light(s.fg) > .6f && light(s.bg) < .6f;
      s.bg = worn.ink("bg", s.bg);
      static const unsigned pale[] = {0xf2f0ea, 0xf2f0ea, 0xe8d8a8, 0xd8dce0}, deep[] = {0x1c1c1e, 0x8a2220, 0x24407c, 0x1f4a34};
      const uint32_t h = worn.seed * 2654435761u >> 28;
      if (light(s.bg) > .6f) s.fg = deep[h & 3];
      else if (!fits) s.fg = pale[h & 3];
    }
    if (const std::string g = worn.get("sign"); g.find("letters") != std::string::npos) {  // straight on the wall
      const std::string band = worn.get("fascia");
      if (band == "sign") return s;
      const unsigned wall = !band.empty() ? worn.ink("fascia", 0) : worn.get("base") == "wall" ? wornWall : worn.ink("base", wornWall);
      if (light(wall) > .5f) s.fg = light(s.bg) < .4f ? s.bg : light(s.fg) < .4f ? s.fg : 0x26262a;
      else s.fg = light(s.fg) > .6f ? s.fg : 0xf0eee8;
    }
    return s;
  }
  Dress worn{};  // of the shop front being built
  bool wornSide = false, wornBrick = false;
  float signTop = 1e9f;  // foot of the ledge over the ground floor, from the foot of the shop
  const Town::Shop *wornOf = nullptr;  // on such a side: whose shop is behind it
  unsigned wornWall = 0;  // of the house
  static Finish boardMat(vec3 c) { return S(c, M_STONE, .85f, 0, .033f); }  // painted wood or sheet out in the weather
  static Finish groundMat(const std::string &s, unsigned c) {
    if (s == "siding") return siding(c);
    if (s == "painted") return S(c, M_BRICK, .9f, 0, .75f);
    return s == "brick" ? S(c, M_BRICK, .9f, 0, .5f) : s == "metal" ? S(c, M_METAL, .45f, 0, .25f) : s == "plain" ? S(c, M_STONE, .85f, 0, .055f) : s == "wood" ? S(c, M_WOOD, .75f) : S(c, M_STONE, .85f, 0, .5f);
  }
  // Frame of a sign that stands out from the wall: x away from it, y up, z along it to the right (side 1) or the left. turned: the words run upwards.
  static MB acrossWall(const MB &m, float x, float y, float side, bool turned) {
    mat4 q = mTrans({x, y, 0});
    const vec3 r = side > 0 ? vec3{0, 0, -1} : vec3{0, 0, 1}, n{side, 0, 0}, u{0, 1, 0}, a = turned ? u : r, b = turned ? r * -1.f : u;
    for (int i = 0; i < 3; i++) q.m[i] = (&a.x)[i], q.m[4 + i] = (&b.x)[i], q.m[8 + i] = (&n.x)[i];
    MB o = m;
    o.X = m.X * q;
    return o;
  }
  static void bladeSign(MB &m, float x0, float w, const Dress &k, const std::string &bs, int font, unsigned bg, unsigned fg) {  // two sided, on an arm
    const bool round = k.has("discblade");
    const float bw = k.num("bw", .85f), bh = round ? bw : k.num("bh", .6f), by = k.num("by", 2.75f), bx = x0 + clampf(k.num("bx", .12f) * w, .15f, w - .15f);
    m.st = S(0x1c1d1f, M_METAL, .5f, 0, .4f);
    m.bbox({bx - .02f, by + bh + .06f, 0}, {bx + .02f, by + bh + .1f, bw + .25f}, 16);
    if (k.has("bhang"))
      for (float z : {.18f + bw * .15f, .18f + bw * .85f}) m.bbox({bx - .012f, by + bh, z - .015f}, {bx + .012f, by + bh + .06f, z + .015f}, 12);
    if (k.has("marqueelights")) {
      m.bbox({bx - .045f, by - .07f, 0}, {bx + .045f, by, bw + .25f}, 0);
      for (float z : {.17f, bw + .18f}) m.box({bx, by + bh * .5f, z}, {.045f, bh * .5f + .08f, .038f});
      m.st = S(0xffedce, M_GLOW, .5f, .45f);
      for (int i = 0; i < 15; i++)
        for (float y : {by + .08f, by + bh - .08f})
          m.ball({bx, y, .18f + bw * (i + .5f) / 15}, {.053f, .034f, .034f}, 5, 3);
      m.st = S(0x252329, M_METAL, .5f);
      const float top = k.num("my", 3.1f) + k.num("mh", 1.1f);
      const float post = k.num("md", 1.7f) * .7f;
      if (by > top) {
        strut(m, {bx, top, post}, {bx, by, post}, .085f, .085f);
        strut(m, {bx, top, post}, {bx, by, .16f}, .06f, .06f);
      }
    }
    const Finish paint = S(k.ink("bbg", bg), M_PLAIN, .5f, k.num("blit", 0));
    if (round) {
      const auto edge = [&](int i) { return vec3{bx, by + bh * (.5f + .5f * sinf(i * TAU / 16)), .18f + bw * (.5f + .5f * cosf(i * TAU / 16))}; };
      const vec3 dx{.055f, 0, 0};
      for (int i = 0; i < 16; i++) m.quad(edge(i) + dx, edge(i + 1) + dx, edge(i + 1) - dx, edge(i) - dx);
      m.bbox({bx - .025f, by + bh - .04f, bw * .5f + .12f}, {bx + .025f, by + bh + .07f, bw * .5f + .24f}, 0);
    } else m.st = paint, m.bbox({bx - .03f, by, .18f}, {bx + .03f, by + bh, .18f + bw}, 0);
    if (k.has("pawncorner")) {
      m.st = S(0x272c31, M_METAL, .65f);
      for (float h : {by, by + bh}) m.box({bx, h, .18f + bw * .5f}, {.06f, .047f, bw * .5f});
      for (float z : {.18f, .18f + bw}) m.box({bx, by + .5f * bh, z}, {.06f, .5f * bh + .08f, .041f});
      for (float side : {-1.f, 1.f}) {
        MB face = acrossWall(m, bx, by, side, false);
        const float x = -side * (.18f + bw * .5f);
        shopName(face, "PAWN", 5, x - .13f, bh - .48f, .042f, bw * .74f, .58f, 0xad3530, 0, false);
        shopName(face, "Stars", 6, x + .26f, bh - .99f, .05f, bw * .6f, .47f, 0x252426, 0, false);
        shopName(face, "Cash", 5, x, 1.03f, .042f, bw * .78f, .47f, 0x252426, 0, false);
        shopName(face, "Gold", 5, x, .44f, .051f, bw * .78f, .47f, 0x252426, 0, false);
      }
      return;
    }
    const auto lines = partList(k.get("blines"));
    if (!round && !lines.empty()) {
      m.st = S(0x272c31, M_METAL, .65f);
      for (float h : {by, by + bh}) m.box({bx, h, .18f + bw * .5f}, {.049f, .03f, bw * .5f});
      for (float z : {.18f, .18f + bw}) m.box({bx, by + .5f * bh, z}, {.049f, .5f * bh + .08f, .03f});
    }
    for (float q : {-1.f, 1.f}) {
      MB o = acrossWall(m, bx, by, q, false);
      const float x = -q * (.18f + bw * .5f);
      if (round) {
        disc(o, x, bh * .5f, bw * .5f, .055f, S(k.ink("discblade", 0), M_METAL, .5f), 16);
        disc(o, x, bh * .5f, bw * .46f, .066f, paint, 16);
      }
      // Keep the paint close to the face so its margin survives a view along the street.
      const float width = bw * (round ? .70f : k.has("marqueelights") ? .77f : .80f);
      if (!round && !lines.empty()) {
        const unsigned ink = k.ink("bfg", fg);
        shopName(o, bs.c_str(), font, x, bh * .84f, .038f, width, bh * .14f, ink, .06f, false);
        const float row = bh * .64f / lines.size();
        for (size_t i = 0; i < lines.size(); ++i)
          shopName(o, lines[i][0].c_str(), 2, x, bh * .72f - (i + .5f) * row, .038f, width, row * .55f, ink, .06f, false);
        continue;
      }
      shopName(o, bs.c_str(), font, x, bh * .5f, round ? .072f : .038f, width, bh * .56f, k.ink("bfg", fg), std::max(.06f, k.num("blit", 0) * 1.6f));
    }
  }
  // Small velvet stands and hinged cases on the jeweller's counter.
  static void jewelleryWindow(MB &m, float c, float r, float f, float z, bool left) {
    const Finish velvet = S(0x23232d, M_PLAIN, .95f), linen = S(0xc6bba8, M_PLAIN, .82f);
    const Finish gold = S(0xc99a50, M_METAL, .27f), silver = S(0xc8c9cc, M_METAL, .26f);
    const float top = f + .52f, d = z + .081f;
    m.st = S(0x44352c, M_PLAIN, .58f);
    m.box({c, f + .26f, d}, {r - .05f, .26f, .073f});
    m.st = linen;
    m.box({c, top, d}, {r - .046f, .018f, .078f});
    for (int i = 0; i < 5; ++i) {
      const int j = left ? i : 4 - i;
      const float x = c + (i - 2) * r * .375f;
      const float y = top + .018f + (j == 2 ? .18f : j == 4 ? .074f : 0);
      m.st = j == 0 || j == 4 ? velvet : linen;
      if (y > top + .02f)
        m.bbox({x - .157f, top, d - .065f}, {x + .157f, y, d + .065f});
      if (j % 2) {
        for (float dx : {-.081f, .081f}) {
          m.st = velvet;
          m.box({x + dx, y + .026f, d}, {.064f, .026f, .058f});
          m.box({x + dx, y + .074f, d - .046f}, {.064f, .068f, .012f});
          m.st = dx > 0 ? gold : silver;
          m.ball({x + dx, y + .067f, d}, {.023f, .019f, .023f}, 7, 4);
        }
        continue;
      }
      const float h = j == 2 ? .42f : .32f;
      m.box({x, y + .044f, d}, {.072f, .044f, .047f});
      m.box({x, y + h * .65f, d}, {.064f, h * .35f, .042f});
      m.ball({x, y + h * .46f, d}, {.144f, h * .35f, .056f}, 10, 6);
      m.st = (j == 2) == left ? gold : silver;
      for (float dir : {-1.f, 1.f}) {
        const vec3 neck{x + dir * .068f, y + h * .86f, d + .044f};
        const vec3 mid{x + dir * .047f, y + h * .55f, d + .059f};
        strut(m, neck, mid, .005f, .005f);
        strut(m, mid, {x, y + h * .36f, d + .06f}, .005f, .005f);
      }
      m.ball({x, y + h * .33f, d + .061f}, {.017f, .024f, .009f}, 7, 4);
    }
  }
  // K-Laba on Dundas. Wigs on small display stands, with a narrow
  // grille along the glass. The opaque room starts behind the shelves.
  static void wigDisplay(MB &m, float a, float b, float f, float H, float z, bool left) {
    const float c = (a + b) * .5f, r = (b - a) * .5f;
    const Finish steel = S(0x605958, M_METAL, .48f), wood = S(0x967058, M_PLAIN, .55f);
    const unsigned shades[] = {0x24191a, 0x603224, 0xb48756, 0x342025, 0x98204b, 0x18161c};
    for (int row = 0; row < 3; ++row) {
      const float y = f + .084f + row * .67f;
      m.st = steel;
      m.box({c, y, z + .078f}, {r - .03f, .016f, .074f});
      for (int i = 0; i < 3; ++i) {
        // Bottles and packages of hair care products between the stands.
        const int slot = i + 3 * row + (left ? 9 : 0);
        const float x = c + (i - 1) * r * .59f, d = z + .08f;
        if (slot == 2 || slot == 5 || slot == 9 || slot == 10 || slot == 13 || slot == 16) {
          const unsigned colours[] = {0x4e696c, 0x724239, 0xb38054, 0x393443, 0x826446, 0x385563};
          for (int j = 0; j < 4; ++j) {
            const float u = x + (j - 1.5f) * .085f, a = .11f + .019f * ((slot + j / 2) % 4);
            m.st = S(colours[(slot + j / 2) % 6], M_PLAIN, .48f);
            if (slot % 2) m.box({u, y + .016f + a, d}, {.04f, a, .052f});
            else m.cyl({u, y, d}, {u, y + a * 2, d}, .04f, .04f, 8);
            m.st = S(0xcac0ab, M_PLAIN, .54f);
            if (!(slot % 2)) m.cyl({u, y + a * 2, d}, {u, y + a * 2 + .049f, d}, .024f, .024f, 8);
            m.box({u, y + a, d + (slot % 2 ? .052f : .04f)}, {.032f, a * .36f, .003f});
          }
          continue;
        }
        const int styles[] = {5, 1, 0, 2, 0, 0, 4, 5, 3, 0, 0, 2, 3, 0, 5, 0, 0, 1};
        const int style = styles[slot];
        const float h = y + .32f + .016f * (slot % 4);
        m.st = wood;
        m.cyl({x, y, d}, {x, y + .19f, d}, .066f, .026f, 8);
        m.ball({x, y + .14f, d}, {.124f, .046f, .049f}, 8, 4);
        m.box({x, y + .208f, d}, {.038f, .085f, .038f});
        m.ball({x, h, d}, {.083f, .116f, .062f}, 9, 6);
        const float length = style % 3 == 0 ? .025f : style % 3 == 1 ? .095f : .145f;
        m.st = S(shades[style], M_PLAIN, .54f);
        m.ball({x, h + .088f, d}, {.116f, .079f, .073f}, 10, 5);
        for (float sign : {-1.f, 1.f}) {
          const float l = length * (sign < 0 ? .85f : 1);
          m.ball({x + sign * .09f, h + .034f - l * .55f, d}, {.044f, .099f + l * .55f, .062f}, 7, 5);
          for (int j = 0; j < 3; ++j)
            m.ball({x + sign * (.065f + .023f * j), h + .036f - l * .65f, d + .048f},
                   {.023f, .065f + l * .66f + .011f * j, .018f}, 5, 4);
        }
      }
    }
    m.st = S(0x28262a, M_METAL, .48f);
    for (int j = 0; j < 6; ++j)
      m.box({c + (j - 2.5f) * r * .305f, (H + f) * .5f, z + .167f}, {.006f, (H - f) * .5f, .006f});
    for (float y : {f + .075f, H - .09f})
      m.box({c, y, z + .17f}, {r, .012f, .012f});
  }
  // Kipps Lane. The fish in a captain's hat separates the two halves of the sign.
  static void kippsFish(MB m, float x, float y, float z, float r) {
    const unsigned ink=0x252129, cream=0xf5edd9, blue=0x204c78, gold=0xd88b36, sea=0x527375;
    auto pt = [&](vec2 p, int layer) { return vec3{x+r*p.x,y+r*p.y,z+.002f*layer}; };
    auto line = [&](int layer,unsigned col,float width,std::initializer_list<vec2> path) {
      m.st = S(col);
      vec2 a = *path.begin();
      for (auto i=path.begin()+1;i!=path.end();++i) {
        strip(m,pt(a,layer),pt(*i,layer),{0,0,1},width*r);
        a=*i;
      }
    };
    auto oval = [&](int layer,unsigned col,float u,float v,float w,float h) {
      const auto edge = [&](int i,float d) {
        const float a = i*TAU/20;
        return pt({u+(w+d)*cosf(a),v+(h+d)*sinf(a)},layer);
      };
      for (int i=0;i<20;i++) {
        m.st=S(ink);
        m.quad(edge(i,0),edge(i,.024f),edge(i+1,.024f),edge(i+1,0));
        m.st=S(col);
        m.quad(pt({u,v},layer),edge(i,0),edge(i+1,0),pt({u,v},layer));
      }
    };
    // A continuous tapered body. Draw the outline over the shared edges.
    const vec2 belly[] = {{.35f,.11f},{.50f,-.06f},{.55f,-.28f},{.53f,-.45f},{.48f,-.56f},{.24f,-.78f}};
    const vec2 back[] = {{.53f,.23f},{.72f,.01f},{.76f,-.28f},{.69f,-.48f},{.64f,-.56f},{.85f,-.84f}};
    for (int i=0;i<5;++i) {
      m.st = S(sea);
      m.quad(pt(belly[i],0),pt(belly[i+1],0),pt(back[i+1],0),pt(back[i],0));
      line(1,ink,.017f,{belly[i],belly[i+1]});
      line(1,ink,.017f,{back[i],back[i+1]});
    }
    line(2,ink,.026f,{belly[5],{.5f,-.73f},back[5]});
    for (int i=0;i<4;i++) line(3,ink,.012f,{{.31f+.149f*i,-.76f},{.51f+.038f*i,-.56f}});
    oval(4,cream,.08f,.14f,.534f,.287f);
    oval(5,gold,.346f,.01f,.087f,.168f);
    oval(6,cream,-.19f,.108f,.412f,.373f);
    for (float u : {-.374f,-.118f}) {
      oval(7,0xffffff,u,.196f,.089f,.131f);
      oval(8,ink,u-.019f,.205f,.046f,.074f);
    }
    line(9,ink,.017f,{{-.5f,-.064f},{-.35f,-.12f},{-.13f,-.086f},{.065f,.04f}});
    line(9,ink,.031f,{{-.466f,-.09f},{-.78f,-.31f}});
    oval(10,blue,-.808f,-.34f,.082f,.093f);
    for (int i=0;i<3;i++) oval(11,sea,-.836f+.052f*(i%2),-.086f+.161f*i,.027f,.027f);
    oval(12,blue,-.169f,.597f,.379f,.191f);
    oval(13,gold,-.18f,.507f,.31f,.085f);
    oval(14,ink,-.27f,.411f,.381f,.059f);
    oval(15,blue,-.304f,.593f,.128f,.122f);
    line(16,cream,.014f,{{-.304f,.67f},{-.304f,.519f}});
    line(16,cream,.014f,{{-.369f,.59f},{-.304f,.519f},{-.239f,.59f}});
  }
  // A red recess beside the charcoal window bay at 225 Dundas.
  void cheRestobar(MB &m, const std::vector<Bay_> &bay, float x, float G, float h) {
    const Finish red = S(0x9e2426,M_PLAIN,.66f), silver = S(0xc5c1bc,M_METAL,.45f);
    const float a = bay[1].a, b = bay[2].b, c = bay[4].a, d = bay[4].b, split = c-.23f;
    m.st = red;
    flatWall(m,x+.08f,split,h,G-.14f,.022f);
    flatWall(m,x+.08f,a,0,h,.022f);
    flatWall(m,b,split,0,h,.022f);
    m.st = silver;
    for (float p : {x+.07f,split}) m.box({p,G*.48f,.035f},{.018f,G*.48f,.025f});
    flatWall(m,x+.06f,split+.02f,G-.14f,G-.115f,.051f);
    flatWall(m,c-.03f,d+.03f,h,h+.04f,.041f);
    for (float p : {a,b,c,d}) m.box({p,h*.5f,.035f},{.024f,h*.5f,.024f});
    for (float p : {a,c}) {
      const float end = p == a ? b : d;
      flatWall(m,p,end,h-.58f,h-.535f,.047f);
      flatWall(m,p,end,2.14f,2.18f,.047f);
    }
    const float door = (a+bay[1].b)*.5f;
    shopName(m,"225",0,door,2.31f,.052f,.46f,.144f,0xf8f5ea);
    m.st = S(0x312d2f,M_METAL,.46f);
    const float menu = (b+split)*.5f;
    m.box({menu,1.62f,.057f},{.195f,.304f,.026f});
    m.st = S(0xd1c4ac,M_PLAIN,.83f);
    flatWall(m,menu-.16f,menu+.16f,1.355f,1.881f,.092f);
    m.st = S(0x67504a,M_PLAIN,.73f);
    for (int j=0;j<8;++j) flatWall(m,menu-.122f,menu+.117f,1.43f+j*.052f,1.439f+j*.052f,.098f);
    // The H shares both its uprights with the C.
    auto monogram = [&](float u,float y,float r,Finish ink) {
      m.st = ink;
      auto end = [&](int j) {
        const float angle = .19f*PI+j*1.62f*PI/36;
        return vec3{u+r*cosf(angle),y+r*sinf(angle),.068f};
      };
      for (int j=0;j<36;++j) strip(m,end(j),end(j+1),{0,0,1},.137f*r);
      for (float t : {-.36f,.25f}) m.box({u+r*t,y,.069f},{r*.074f,r*.91f,.016f});
      m.box({u+r*.14f,y,.069f},{r*.51f,r*.076f,.016f});
    };
    monogram((a+b)*.5f,(h+G-.14f)*.5f,.333f,silver);
    const float mid = (c+d)*.5f, r = std::min(.34f,(d-c)*.12f);
    const Finish scarlet = S(0xd21b28,M_PLAIN,.52f,.08f);
    monogram(mid-2.31f*r,h+.54f,r,scarlet);
    shopName(m,"CHE",0,mid+.19f*r,h+.63f,.08f,r*3.17f,.43f,0xf8f4ea,.09f,false);
    shopName(m,"RESTOBAR",0,mid+.19f*r,h+.338f,.08f,r*3.17f,.142f,0xf8f4ea,.08f,false);
    emblem(m,"star",mid+2.48f*r,h+.62f,r*.69f,.08f,scarlet,red);
  }

  // The two sets of menu lettering share a marquee with the outlined script.
  static void encoreBoard(MB &m, float x, float y, float z, float w, float h) {
    const unsigned cream = 0xfff6ed;
    m.st = S(0x2c292e,M_PLAIN,.81f);
    flatWall(m,x-w*.489f,x+w*.489f,y-h*.45f,y+h*.45f,z);
    for (float d : {-1.f,1.f}) {
      const float c = x+d*w*.342f;
      shopName(m,d<0 ? "BURGERS" : "COOKIES",2,c,y+h*.124f,z+.016f,w*.224f,h*.262f,cream,.08f,false);
      shopName(m,d<0 ? "& FRIES" : "& SHAKES",2,c,y-h*.128f,z+.016f,w*.224f,h*.262f,cream,.08f,false);
      m.st = S(0xc62a32,M_PLAIN,.65f,.05f);
      for (float t : {-.282f,.282f})
        flatWall(m,c-.096f*w,c+.096f*w,y+t*h-.022f,y+t*h+.022f,z+.012f);
      for (int i=-1;i<2;++i)
        m.box({x+d*w*.162f,y+i*.17f*h,z+.021f},{w*.034f,.042f,.012f});
      m.st = S(0x9c9688,M_METAL,.54f);
      for (int i=-32;i<=32;++i)
        m.box({x+i*w*.015f,y+d*h*.45f,z+.021f},{.021f,.021f,.013f});
    }
    for (int j=0;j<8;++j)
      shopName(m,"Encore",5,x+.046f*cosf(j*PI/4),y+.105f+.046f*sinf(j*PI/4),z+.042f+j*.006f,w*.331f,h*.622f,0xc82028,.07f,false);
    shopName(m,"Encore",5,x,y+.105f,z+.103f,w*.331f,h*.622f,cream,.08f,false);
  }

  void groundFloor(MB &m, float x0, float w, float G, const Fascia &s, bool blank, unsigned trim, int seed, float u, int neon, const Dress &k, bool side) {
    Rng r(seed * 31 + 7);
    std::string sign = blank ? k.part("sign", "none") || k.part("sign", "letters") ? "none" : "board" : side && !k.has("sidesign") ? "none" : side ? k.part("sign", "letters") ? "letters" : "board" : k.get("sign", "board");
    if (sign == "none" && !blank && !side && !k.own) sign = "board";  // whoever is in there has a name to show
    const auto has = [&](const char *q) { return ("," + sign + ",").find("," + std::string(q) + ",") != std::string::npos; };
    const bool house = k.get("base") == "wall";
    const unsigned base = house ? wornWall : k.ink("base", trim);
    const std::string mat = house ? wornBrick ? "brick" : "stone" : k.get("gmat", !k.own || strcmp(k.own->get("base"), k.own->get("wall")) ? "stone" : k.own->get("mat", "brick"));  // a front in one colour has one wall
    const Finish wall = mat == "stucco" ? S(base, M_PLAIN, .88f) : groundMat(mat, base), frame = S(k.ink("gframe", 0x1c1f20), M_PLAIN, .45f);
    const float pier = std::min(k.num("pier", .28f), w * .2f), foot = clampf(k.num("foot", .5f), 0, clampf(k.num("open", 2.85f), 2.1f, G - .15f) - 1), deep = clampf(k.num("deep", .7f), .1f, 2.4f);
    const float setback = clampf(k.num("setback", .16f), .16f, 2.f);
    const bool named = !blank && !side && !k.own;
    const float raised = side || blank ? 0 : k.num("raise", 0), roof = std::min(G + raised, signTop);  // up to there one sees a sign: a ledge stands out over a raised wall too
    const float row = signTop < 1e8f ? G - .08f : G, H = clampf(k.own ? k.num("open", 2.85f) : std::min(k.num("open", 2.85f), row - (k.get("fascia").empty() ? .54f : .80f)), 2.1f, G - .15f);  // row: the same for all shops beside each other, let or not
    const bool board = has("board") || has("box");
    const std::string band = k.get("fascia");
    const float bandy = band.empty() ? G : std::min(G, H + 2.6f);  // its top
    const unsigned bandc = band == "sign" ? s.bg : k.ink("fascia", 0);
    const float share = k.num("sw", 99);
    const float eave = side || (!k.own && row - H - .36f - .22f * k.num("eave", 0) < .4f) ? 0 : k.num("eave", 0);  // none along the whole row where signs over it would find no room
    float sh = std::min(k.num("sh", board ? .84f : .55f), 3.f), sy = k.num("sy", !band.empty() ? (H + .34f + bandy - sh) * .5f : eave > .3f ? H + .42f : board ? std::min(H + .14f, G - sh - .05f) : H + (G - H - sh) * .5f);
    float wrapHeight = sh;
    if (named) {  // the look asks for a size, the wall has room for so much: clear of band, canopy, awning and ledge, also for eyes 9 m away on the pavement
      const float cloth = !board && k.get("awn", s.awn > 0 ? "" : "none") != "none" ? k.num("awny", H + .3f) + .03f : 0;
      const float low = std::max({!band.empty() ? H + .36f : board ? 0.f : H + .06f, eave > .3f ? H + .36f + .22f * eave : 0.f, cloth}), ink = board ? 1.f : .8f, high = roof - (board ? 0.f : .04f);
      if (const float c = sy + sh * .5f; c - ink * sh * .5f < low - .01f || c + ink * sh * .5f > high + (board ? .06f : .02f)) {
        sh = std::min(sh, std::max(.34f, high - low) / ink);
        sy = clampf(c, low + ink * sh * .5f, std::max(low + ink * sh * .5f, high - ink * sh * .5f)) - sh * .5f;
      }
      if (!board) {
        // Loose letters have only ink * sh of clear wall. Keep both rows
        // inside the nearer edge, with a little bare fascia above and below.
        const float centre = sy + sh * .5f, top = band.empty() || raised > 0 ? high : std::min(high, bandy);
        wrapHeight = .85f * std::min({ink * sh, 2 * (centre - low), 2 * (top - centre)});
      }
    }
    const bool taverna = k.has("taverna");
    const float sw = std::min(w - .1f, share <= 1 ? share * w : share), sx = x0 + clampf(side && taverna ? w : k.num("sx", .5f) * w, sw * .5f + .05f, w - sw * .5f - .05f);
    std::vector<Bay_> bay = groundPlan(side && k.has("side") ? k.get("side") : k.get("plan", (seed & 3) == 1 ? "win:2,door,win:2" : "win:4,door,win:.8"), x0 + pier, x0 + w - pier, !(k.own && k.own->has(side ? "side" : "plan")) && (seed >> 3 & 1), !side);
    if (side && k.has("mexican") && w > 7)
      bay = groundPlan("wall:3.87,win:2.7,wall:1.96", x0 + pier, x0 + w - pier, false, false);
    if (k.has("fold"))
      for (auto &q : bay)
        if (q.k == 'g') q.k = 't';  // the photo was taken before opening time: there is a door behind the folding gate
    const Finish pane_ = shopGlass(side ? wornOf : shopNow, side && wornOf ? wornOf->trade : shopNow ? shopNow->trade : 'o', side && wornOf ? wornOf->name * 31u : k.seed);
    const auto glass = [&](float p, float q, float y0, float y1, float z, bool window = false) {
      m.st = pane_;
      const float start = window ? u : doorRoom(u);
      // A wide shop can span several 25.2 m rooms. Keep each opening
      // in the same trade, restarting after a solid pier if needed.
      const float origin = floorf(start / 25.2f) * 25.2f;
      const float left = start + q - x0 > origin + 25.15f ? origin + 2.7f : start + p - x0;
      m.quadUV({p, y0, z}, {q, y0, z}, {q, y1, z}, {p, y1, z}, {left, y0, std::min(origin + 25.15f, left + q - p), y1});
    };
    // At the Mechanics Institute only the arched entry has painted leaves.
    const auto paintedDoor = [&](const Bay_ &q) {
      return k.has("leaf") && (q.k == 'a' || !k.has("institute"));
    };
    const bool lazer = !side && !blank && k.own && k.own->is("mark", "lazer");
    if (lazer) {
      // Red metal below the upstairs lights and around the recessed entrance.
      m.st = S(k.ink("frame", 0x95222c), M_METAL, .66f);
      m.bbox({x0 + .16f * w, H, -.02f}, {x0 + .84f * w, G, .12f}, 16);
      if (!farView) {
        m.bbox({x0 + .16f * w, H, .12f}, {x0 + .84f * w, H + .045f, .144f}, 16);
        for (auto &q : bay)
          if (q.k == 't') {
            m.bbox({q.a - 1.34f, 0, -.02f}, {q.a, H, .045f}, 16);
            m.bbox({q.b - .045f, 0, -.02f}, {q.b + .045f, H, .045f}, 16);
            m.st = S(0x231e26, M_PLAIN, .77f);
            m.bbox({q.a - 1.17f, .61f, .045f}, {q.a - .23f, H - .49f, .077f}, 16);
            m.st = S(0xada59a, M_METAL, .63f);
            m.box({q.a - .88f, H - .19f, .13f}, {.12f, .078f, .09f});
            m.st = S(0xede5d4, M_GLOW, .5f, .23f);
            m.box({q.a - .88f, H - .21f, .222f}, {.105f, .048f, .008f});
          }
        const float x = x0 + w - .52f;
        m.st = S(0x4a3031, M_METAL, .67f);
        m.cyl({x, 2.46f, 0}, {x, 2.46f, .05f}, .148f, .148f, 16);
        m.st = S(0x702026, M_METAL, .57f);
        m.cyl({x, 2.46f, .05f}, {x, 2.46f, .11f}, .141f, .119f, 16);
        m.st = S(0xbaa698, M_METAL, .42f);
        m.cyl({x, 2.46f, .11f}, {x, 2.46f, .129f}, .019f, .019f, 8);
      }
    }
    if (farView) {  // side by side in one plane: the coarse levels would let layers fight
      const bool b = board && sy + sh < bandy - .02f && sy >= H;
      for (auto &q : bay)
        if (!q.open())
          m.st = wall, flatWall(m, q.a, q.b, 0, H);
        else {
          const float f = q.k == 'w' ? foot : 0;
          m.st = q.k == 'w' ? S(k.ink("footc", s.trim), M_PLAIN, .6f) : frame;
          if (f > .1f) flatWall(m, q.a, q.b, 0, f);
          if (q.k == 'g' || (q.k != 'w' && paintedDoor(q))) m.st = S(k.ink("leaf", 0x9a9c9c), M_PLAIN, .6f), flatWall(m, q.a, q.b, 0, H);
          else glass(q.a, q.b, f > .1f ? f : 0, H, 0, q.k == 'w');
        }
      m.st = wall;
      flatWall(m, x0, x0 + pier, 0, H), flatWall(m, x0 + w - pier, x0 + w, 0, H);
      flatWall(m, x0, x0 + w, bandy, G);
      if (!band.empty()) m.st = S(bandc, M_PLAIN, .6f);
      flatWall(m, x0, x0 + w, H, b ? sy : bandy);
      if (!b) return;
      flatWall(m, x0, x0 + w, sy + sh, bandy);
      flatWall(m, x0, sx - sw * .5f, sy, sy + sh), flatWall(m, sx + sw * .5f, x0 + w, sy, sy + sh);
      m.st = S(blank ? rgb(trim) * .75f : rgb(s.bg), M_PLAIN, .55f);
      flatWall(m, sx - sw * .5f, sx + sw * .5f, sy, sy + sh);
      return;
    }
    // the wall and its holes
    m.st = wall;
    stainedWall(m, x0, x0 + w, H, G, 0, 0, .35f);
    flatWall(m, x0, x0 + pier, 0, H), flatWall(m, x0 + w - pier, x0 + w, 0, H);
    for (auto &q : bay)
      if (!q.open()) flatWall(m, q.a, q.b, 0, H);
    const bool rolled = !side && !blank && k.has("rolledglass");
    const bool produce = !side && !blank && k.has("produce");
    if (!blank && !side && taverna && bay.size() == 6 && w > 10) {
      // Facing Hyde Park Road the timber runs on past the double doors.
      const float end = x0 + w;
      for (int i = 0; i < 7; ++i) {
        const float y = sy + i * sh / 7;
        m.st = S(i % 2 ? 0x89523b : 0x805039, M_WOOD, .78f);
        m.bbox({sx + .5f * sw, y, -.01f}, {end, y + sh / 7 - .009f, .128f}, 16);
      }
      m.st = S(0xb9b2a9, M_STONE, .87f);
      for (int i : {1, 3}) m.bbox({bay[i].a, 0, -.01f}, {bay[i].b, sy, .044f}, 16);
      m.bbox({bay[5].a, 0, -.01f}, {end, 1.21f, .046f}, 16);
      m.bbox({bay[4].a, 0, 0}, {bay[4].b, 1.21f, .046f}, 16);
      m.box({(bay[4].a + end) * .5f, 1.22f, .046f}, {(end - bay[4].a) * .5f, .04f, .065f});
      m.box({(bay[0].a + bay[0].b) * .5f, .613f, .05f}, {(bay[0].b - bay[0].a) * .5f, .053f, .074f});
      m.st = S(0x54535a, M_PLAIN, .84f);
      m.bbox({bay[5].a + .05f, 1.26f, 0}, {end, sy, .024f}, 16);
    }
    if (!side && !blank && k.get("mark") == "racquets") {
      // Oxford Street plaza. A stone skirt below the stucco and a
      // continuous concrete walk between the shop and the parking lot.
      m.st = S(0x979186, M_STONE, .84f);
      // The ground falls along the shop and away from the door.
      // Carry the walk down in two shallow steps to the asphalt.
      for (int i = 0; i < 2; ++i) {
        vec3 a{x0, -.38f, i ? 1.14f : -.01f}, b{x0 + w, i ? .115f : .266f, i ? 1.58f : 1.14f};
        m.bbox(a, b);
        hold(m, a, b, SF_CONCRETE, false);
      }
      m.st = S(0x786d64, M_STONE, .91f);
      for (auto &q : bay)
        if (!q.open()) m.bbox({q.a, .072f, -.01f}, {q.b, 1.14f, .056f}, 16);
      for (float x : {x0, x0 + w - pier})
        m.bbox({x, .072f, -.01f}, {x + pier, 1.14f, .056f}, 16);
      m.st = S(0xd9d4c8, M_PLAIN, .68f);
      m.box({sx, 3.024f, .104f}, {w * .5f, .088f, .194f});
    }
    if (rolled) {
      // Richmond Street. Steel lintel above the two rounded shop windows.
      m.st = S(0xa4a6a6, M_METAL, .38f);
      m.box({sx, H + .086f, .048f}, {w * .5f - pier + .09f, .091f, .17f});
      m.st = S(0x505256, M_METAL, .55f);
      m.box({sx, H + .017f, .177f}, {w * .5f - pier + .08f, .025f, .056f});
    }
    if (produce) {
      m.st = S(0x82473c, M_BRICK, .88f);
      for (float x : {x0, x0 + w - pier})
        m.bbox({x, 0, 0}, {x + pier, G, .093f}, 16);
      m.st = S(0x252533, M_METAL, .58f);
      m.bbox({x0 + pier, H, 0}, {x0 + w - pier, H + .27f, .084f}, 16);
    }
    const bool cubana = !side && !blank && k.has("cubana");
    if (cubana) {
      // Hamilton Road. Blue stucco between brick piers, a red band,
      // white surrounds and a small red letter box left of the door.
      m.st = S(0x793e33, M_BRICK, .87f);
      for (float x : {x0, x0 + w - .78f}) m.bbox({x, 0, 0}, {x + .78f, G, .063f}, 16);
      m.st = S(0xb23338, M_PLAIN, .68f);
      m.bbox({x0 + .65f, H, 0}, {x0 + w - .65f, sy - .08f, .115f}, 16);
      for (const auto &q : bay) if (q.k == 'w') {
        m.st = frame;
        for (float x : {q.a - .25f, q.b}) m.bbox({x, 0, 0}, {x + .25f, H, .056f}, 16);
        m.bbox({q.a, H - .33f, -.16f}, {q.b, H, .056f}, 16);
      } else if (q.k == 'd') {
        m.st = S(base, M_PLAIN, .64f);
        m.box({sx, H - .29f, .047f}, {.82f, .289f, .079f});
        shopName(m, "411", 0, sx, H - .366f, .14f, .48f, .167f, 0xf4efe4);
        m.st = S(0xab2e32, M_METAL, .55f);
        m.box({q.a - .36f, 1.17f, .074f}, {.203f, .106f, .08f});
        m.box({q.a - .36f, 1.278f, .089f}, {.217f, .016f, .109f});
      }
    }
    if (mat == "siding" && k.has("stonefoot")) {
      const auto baseCourse = [&](float a, float b) {
        m.st = S(k.ink("stonefoot", 0x978d81), M_BRICK, .9f, 0, 1);
        flatWall(m, a, b, 0, foot + .19f, .014f);
        m.st = S(trim, M_STONE, .8f, 0, .5f);
        m.bbox({a, foot + .19f, 0}, {b, foot + .25f, .05f}, 16);
      };
      baseCourse(x0, x0 + pier);
      baseCourse(x0 + w - pier, x0 + w);
      for (const auto &q : bay) if (!q.open()) baseCourse(q.a, q.b);
      m.st = wall;
    }
    const auto left = [&](float x, float z, float y0, float y1) { m.quad({x, y0, 0}, {x, y0, z}, {x, y1, z}, {x, y1, 0}); };  // the sides of a hole, left one looks right
    const auto right = [&](float x, float z, float y0, float y1) { m.quad({x, y0, z}, {x, y0, 0}, {x, y1, 0}, {x, y1, z}); };
    const float mid = x0 + w * .5f;
    float doorA = mid, doorB = mid;
    int openNo = 0;
    for (size_t n = 0; n < bay.size(); n++) {
      const Bay_ &q = bay[n];
      if (!q.open()) continue;
      const float W_ = q.b - q.a, c = (q.a + q.b) * .5f, R = W_ * .5f;
      const std::string top = q.k == 'a' ? "arch" : k.get("top", "flat");
      const float rise = top == "flat" || q.k == 'g' ? 0 : std::min(top == "seg" ? W_ * .16f : top == "point" ? W_ * .8f : R, H - 1.4f);
      const auto curve = [&](float x) {
        const float t = clampf(fabsf(x - c) / R, 0, 1);
        return H - rise + rise * (top == "arch" ? sqrtf(std::max(0.f, 1 - t * t)) : top == "point" ? 1 - powf(t, 1.7f) : 1 - t * t);
      };
      if (rise > 0) {
        const int N = 10;
        for (int i = 0; i < N; i++) {
          const float p = lerp(q.a, q.b, (float)i / N), e = lerp(q.a, q.b, (i + 1.f) / N), yp = curve(p), ye = curve(e);
          m.st = wall;
          m.quad({p, yp, 0}, {e, ye, 0}, {e, H, 0}, {p, H, 0});
          m.quad({p, yp, -.2f}, {e, ye, -.2f}, {e, ye, 0}, {p, yp, 0});
          if (k.has("ring")) {
            const float g = 1 + .22f / R, h = .24f;
            m.st = S(k.ink("ring", 0xd8ccb0), M_STONE, .8f, 0, .5f);
            m.quad({p, yp, .035f}, {e, ye, .035f}, {c + (e - c) * g, ye + h, .035f}, {c + (p - c) * g, yp + h, .035f});
          }
        }
      }
      const float up = H - rise;  // where the sides end
      if (!blank && !side && k.has("flowers")) {
        std::vector<vec2> way{{q.a, 0}, {q.a, up}};
        for (int i = 1; i < 10 && rise > 0; i++) way.push_back({lerp(q.a, q.b, i / 10.f), curve(lerp(q.a, q.b, i / 10.f))});
        way.push_back({q.b, up}), way.push_back({q.b, 0});
        flowersRound(m, k, openNo, way, (uint32_t)seed);
      }
      openNo++;
      if (q.k == 'g') {
        m.st = wall;
        left(q.a, -.2f, 0, H), right(q.b, -.2f, 0, H);
        m.quad({q.a, H, -.2f}, {q.b, H, -.2f}, {q.b, H, 0}, {q.a, H, 0});
        m.st = S(k.ink("gatecol", k.ink("leaf", 0xb4b6b4)), M_PLAIN, .5f);
        flatWall(m, q.a, q.b, 0, H, -.18f);
        for (int i = 1; i < 5; i++) m.bbox({q.a, H * i / 5 - .02f, -.18f}, {q.b, H * i / 5 + .02f, -.15f}, 16);
        continue;
      }
      if (q.k == 'w') {
        const bool showcase = k.has("showcase") && c > x0 + w * .5f;
        const float z = -setback, f = showcase ? .91f : std::max(foot, .06f), mull = std::max(.35f, k.num("mull", 1.9f)), tran = k.num("tran", 0);
        if (rolled) {
          // Both panes turn in towards the entrance. Run the stainless rails
          // and red kick panels along the same quarter circle as the glass.
          const bool l = c < sx;
          const float rad = .48f, axis = l ? q.b - rad : q.a + rad;
          const Finish steel = S(0x989895, M_METAL, .31f), red = S(k.ink("footc", 0xa02424), M_PLAIN, .42f);
          const auto at = [&](int i) {
            if (i == 0) return vec3{l ? q.a : q.b, 0, 0};
            float a = (i - 1) * PI / 16;
            return vec3{axis + (l ? rad : -rad) * sinf(a), 0, rad * (cosf(a) - 1)};
          };
          for (int i = 0; i < 9; ++i) {
            const vec3 a = at(l ? i : i + 1), b = at(l ? i + 1 : i);
            const auto piece = [&](float y, float h, Finish mat) {
              m.st = mat;
              m.quadUV({a.x, y, a.z}, {b.x, y, b.z}, {b.x, h, b.z}, {a.x, h, a.z},
                       {u + a.x - x0, y, u + b.x - x0, h});
            };
            piece(0, .26f, steel);
            piece(.26f, f, red);
            piece(f, H, pane_);
            m.st = steel;
            for (float y : {.26f, f, f + .49f, f + .98f, H})
              strut(m, a + vec3{0, y, 0}, b + vec3{0, y, 0}, .024f, .024f);
            if (i) {
              m.st = wall;
              m.quad({a.x, H, a.z}, {b.x, H, b.z}, {b.x, H, 0}, {a.x, H, 0});
            }
          }
          m.st = steel;
          for (vec3 v : {at(0), at(9)}) m.box(v + vec3{0, H * .5f, 0}, {.037f, H * .5f, .037f});
          continue;
        }
        m.st = wall;
        const float bottom = setback > .16f ? 0 : f;
        left(q.a, z, bottom, up), right(q.b, z, bottom, up);
        if (rise <= 0) m.quad({q.a, H, z}, {q.b, H, z}, {q.b, H, 0}, {q.a, H, 0});
        glass(q.a, q.b, f, H, showcase ? .32f : z, true);
        if (!side && !blank && k.has("fishboard") && W_ > 1.8f) {
          // Grey clapboard above the low window and two dark louvred shutters.
          const float top=H-.53f;
          m.st = wall;
          m.bbox({q.a,top,z+.08f},{q.b,H,.014f},0);
          m.bbox({q.a,0,-.008f},{q.b,f,.014f},0);
          m.st = frame;
          for (float v : {top,f}) m.box({c,v,.018f},{R+.072f,.054f,.054f});
          for (float u : {q.a,q.b}) m.box({u,(top+f)*.5f,.018f},{.048f,(top-f)*.5f,.054f});
          for (float u : {q.a-.41f,q.b+.41f}) {
            m.st = S(0x26282b,M_WOOD,.72f);
            m.box({u,(top+f)*.5f,.055f},{.329f,(top-f)*.5f+.06f,.057f});
            m.st = S(0x414343,M_WOOD,.8f);
            for (float v=f+.068f;v<top-.056f;v+=.064f)
              m.box({u,v,.121f},{.267f,.016f,.014f});
          }
          m.st = S(0x22657a,M_PLAIN,.69f);
          flatWall(m,q.a+.063f,q.b-.063f,f+.095f,f+.34f,z+.035f);
          shopName(m,"www.kippslanefish.com",0,c,f+.218f,z+.045f,W_*.76f,.109f,0xf2eee9,.06f,false);
          shopName(m,"OPEN",6,q.b-.49f,top-.262f,z+.047f,.681f,.235f,0x52edd6,.58f,false);
          for (int j=-1;j<=1;j++) {
            const float u = c+j*.52f;
            const float v = f+.61f+(j==0?.256f:0);
            m.st = S(0xf7efe0);
            flatWall(m,u-.172f,u+.172f,v-.128f,v+.128f,z+.031f);
            m.st = S(j ? 0x436675 : 0x985338);
            flatWall(m,u-.139f,u+.139f,v+.045f,v+.095f,z+.034f);
            for (int l=0; l<3; ++l)
              flatWall(m,u-.129f,u+(l==2?.035f:.119f),v-.044f*l,v+.014f-.044f*l,z+.034f);
          }
        }
        if (!side && !blank && k.has("groomer") && W_ > 1.2f) {
          // Hairy Barkers, Dundas Street. The name is on the shade in
          // the right window. The left one has horizontal slats.
          const float shade = z + .026f;
          m.st = S(0xcac8bf, M_PLAIN, .82f);
          flatWall(m, q.a + .05f, q.b - .05f, f + .065f, H - .05f, shade);
          if (openNo == 1) {
            m.st = S(0xa5a39e, M_PLAIN, .84f);
            for (float y = f + .17f; y < H - .08f; y += .094f)
              flatWall(m, q.a + .06f, q.b - .06f, y, y + .012f, shade + .008f);
          } else {
            shopName(m, "HAIRY", 1, c, H - .56f, shade + .022f, W_ * .66f, .29f, 0x242435, 0, false);
            shopName(m, "BARKERS", 1, c, H - .94f, shade + .022f, W_ * .84f, .29f, 0x242435, 0, false);
            m.st = S(0x304571, M_PLAIN, .66f);
            flatWall(m, q.a + .06f, q.b - .06f, f + .32f, f + .64f, shade + .01f);
          }
          m.st = frame;
          for (float x : {q.a - .046f, q.b + .046f})
            m.box({x, H * .5f, .025f}, {.072f, H * .5f, .079f});
          m.box({c, f - .03f, .04f}, {R + .05f, .096f, .096f});
        }
        if (!side && !blank && k.has("jewellery") && W_ > 1.96f && H - f > 1.3f)
          jewelleryWindow(m, c, R, f, z, openNo == 1);
        if (!side && !blank && k.has("sumner") && W_ > 1.96f && H - f > 1.3f) {
          // Pale inset panels on the fronts of both cases.
          m.st = S(0x988977, M_METAL, .43f);
          flatWall(m, c-R+.09f, c+R-.09f, f+.047f, f+.47f, z+.164f);
          m.st = S(0xc6c6b9, M_PLAIN, .59f);
          flatWall(m, c-R+.117f, c+R-.117f, f+.074f, f+.442f, z+.171f);
        }
        if (!side && !blank && k.has("wigs") && W_ > 1.24f && H - f > 2.04f)
          wigDisplay(m, q.a, q.b, f, H, z, openNo == 1);
        if (!side && !blank && k.has("newsstand") && W_ > 1.3f) {
          // News Depot. Wire display rack inside the lower half of the glass.
          m.st = S(0xc2bfb6, M_METAL, .53f);
          for (int i = 1; i < 10; i++)
            m.box({lerp(q.a, q.b, i * .1f), f + .48f, z + .019f}, {.009f, .48f, .009f});
          for (float y : {.11f, .47f, .89f})
            m.box({c, f + y, z + .036f}, {R, .012f, .014f});
          const unsigned cover[] = {0x40545d, 0xb05446, 0xb3aa91, 0x44675a, 0x49465d};
          for (int i = 0; i < 7; i++) {
            if (i == 1 || i == 4) continue;
            const float x = lerp(q.a, q.b, .14f + i * .12f), y = f + (i & 1 ? .48f : .12f);
            m.st = S(cover[(i + n) % 5], M_PLAIN, .76f);
            m.box({x, y + .165f, z + .068f}, {.115f, .165f, .016f});
            m.st = S(0xe4d8bd);
            flatWall(m, x - .095f, x + .095f, y + .25f, y + .30f, z + .089f);
            flatWall(m, x - .078f, x + .01f, y + .047f, y + .06f, z + .089f);
            m.st = S(0x28252a);
            flatWall(m, x - .095f, x + .095f, y + .086f, y + .218f, z + .089f);
          }
        }
        if (!side && !blank && k.has("cobbler") && openNo == 1 && W_ > 3.f) {
          // Three panes to the left of the door on York Street.
          m.st = S(s.bg, M_PLAIN, .63f);
          flatWall(m, q.a, q.b, H - .34f, H, z + .018f);
          const char *line[] = {"WE SELL", "COWBOY", "BOOTS"};
          for (int i = 0; i < 3; i++)
            shopName(m, line[i], 10, lerp(q.a, q.b, (i + .5f) / 3), H - .18f, z + .038f, W_ / 3 - .2f, .24f, 0xe3e2d6, .04f, false);
        }
        if (produce) {
          // Dundas Street. A pale strip and panels of fruit and vegetables below the glass.
          m.st = S(0xbddeea, M_PLAIN, .83f);
          flatWall(m, q.a, q.b, .89f, 1.25f, z + .018f);
          m.st = S(0x2a4a36, M_PLAIN, .83f);
          flatWall(m, q.a, q.b, f, .89f, z + .018f);
          const unsigned fruit[] = {0x94422a, 0xdeb545, 0xcb6530, 0x709438, 0x9f2b32};
          for (int i = 0; i < 10; ++i) {
            const float x = lerp(q.a, q.b, (i + .5f) * .1f), y = .38f + .27f * ((i + n) % 2);
            disc(m, x, y, .18f, z + .024f + (i % 2) * .006f, S(fruit[(i + n) % 5]), 10);
            disc(m, x + .067f, y + .17f, .055f, z + .038f, S(0x91ac45), 6);
          }
        }
        if (k.has("pawglass") && !blank && W_ > 1.46f && (!side || openNo == 1)) {
          // A Village Tail. The red oval and lettering sit on the glass.
          const float r = std::min(.83f, W_ * .4f), y = 1.784f;
          const unsigned ink = 0xb31b28;
          const auto oval = [&](float x, float h, float rx, float ry, float depth) {
            m.st = S(ink, M_PLAIN, .57f);
            const auto point = [&](int i) {
              const float a = i * TAU / 44;
              return vec3{x + rx * cosf(a), h + ry * sinf(a), z + depth};
            };
            for (int i = 0; i < 44; ++i) strip(m, point(i), point(i + 1), {0, 0, 1}, .034f);
          };
          oval(c, y, r, .82f * r, .031f);
          const float x = c - .54f * r, h = y + .46f * r;
          oval(x, h, .238f * r, .235f * r, .041f);
          const Finish red = S(ink, M_PLAIN, .57f);
          disc(m, x, h - .055f * r, .084f * r, z + .045f, red, 10);
          for (int j = 0; j < 4; ++j)
            disc(m, x + (j - 1.5f) * .086f * r, h + (j == 0 || j == 3 ? .04f : .106f) * r, .041f * r, z + .045f, red, 9);
          shopName(m, "A VILLAGE", 0, c + .232f * r, y + .35f * r, z + .048f, .96f * r, .22f * r, ink, 0, false);
          shopName(m, "TAIL", 10, c, y - .067f * r, z + .035f, 1.66f * r, .69f * r, ink, 0, false);
          m.st = red;
          const auto loop = [&](int i) {
            const float a = i * TAU / 30;
            return vec3{c + r * .37f * cosf(a), y + r * (.093f * sinf(2 * a) - .53f), z + .038f};
          };
          for (int i = 0; i < 30; ++i) strip(m, loop(i), loop(i + 1), {0, 0, 1}, .016f);
          // Painted panel and mouldings below the display glass.
          m.st = S(0x7e1923, M_WOOD, .75f);
          m.box({c, f - .024f, .025f}, {W_ * .5f, .034f, .055f});
          for (float u : {.12f, f - .115f})
            m.box({c, u, .017f}, {W_ * .5f - .123f, .025f, .022f});
          for (float a : {q.a + .145f, q.b - .145f})
            m.box({a, f * .5f, .017f}, {.025f, f * .5f - .119f, .022f});
          // Little bags on the sill, below the lettering.
          const unsigned paper[] = {0x856243, 0x344855, 0xb69668, 0x476051};
          for (int j = 0; j < 6; ++j) {
            const float a = lerp(q.a, q.b, (j + 1.f) / 7), t = f + .284f + (j % 3) * .052f;
            m.st = S(paper[(j + n) % 4], M_PLAIN, .87f);
            m.bbox({a - .087f, f + .06f, z + .01f}, {a + .087f, t, z + .085f}, 16);
            m.box({a, t, z + .043f}, {.095f, .013f, .046f});
            m.st = S(0xd4c5a3, M_PLAIN, .78f);
            flatWall(m, a - .057f, a + .057f, t - .15f, t - .06f, z + .091f);
          }
        }
        if (!side && !blank && k.get("mark") == "charcoal" && W_ > 2) {
          // Food cards on the glass at Val's. Keep the centre clear.
          for (float d : {-1.f, 1.f}) {
            const float x = c + d * W_ * .268f, y = f + (d > 0 ? .775f : .469f);
            m.st = S(0xe5dcc7, M_PLAIN, .76f);
            flatWall(m, x - .308f, x + .308f, y - .375f, y + .375f, z + .034f);
            m.st = S(0x53362b);
            flatWall(m, x - .269f, x + .269f, y - .206f, y + .306f, z + .038f);
            disc(m, x, y + .049f, .215f, z + .043f, S(0xd8b069), 22);
            for (int i = 0; i < 3; ++i) {
              m.st = S(i == 2 ? 0x7f8b41 : 0x8f4727);
              const float u = x + (i - 1) * .079f;
              strip(m, {u - .049f, y - .059f, z + .051f}, {u + .049f, y + .157f, z + .051f}, {0, 0, 1}, .054f);
            }
            m.st = S(0x904329);
            flatWall(m, x - .19f, x + .19f, y - .298f, y - .256f, z + .039f);
          }
        }
        if (!side && !blank && k.get("mark") == "racquets" && W_ > 1.3f) {
          // Three strung frames hanging by the window, grips down.
          m.st = S(0x433738, M_METAL, .47f);
          m.box({c, 1.955f, z + .046f}, {.56f, .014f, .018f});
          for (float x : {c - .538f, c + .538f})
            m.box({x, (H + 1.955f) * .5f, z + .046f}, {.008f, (H - 1.955f) * .5f, .008f});
          for (int i = -1; i <= 1; ++i) {
            const unsigned paint = i < 0 ? 0x476488 : i ? 0xc89349 : 0x993527;
            emblem(m, "strung", c + .397f * i, 1.603f, .34f, z + .06f, S(paint), S(0x353131));
          }
        }
        if (!side && !blank && k.has("windowsay") && openNo == 1 && q.b - q.a > 2.5f) {
          // Recker Art has its name on the glass next to the recessed entrance.
          const std::string label = k.get("windowsay");
          const float x = lerp(q.a, q.b, .75f), width = std::min(1.86f, .42f * (q.b - q.a));
          shopName(m, label.c_str(), s.font, x + .02f, 1.425f, z + .02f, width, .39f, 0x101010, 0, false);
          shopName(m, label.c_str(), s.font, x, 1.46f, z + .04f, width, .39f, s.fg, .07f, false);
        }
        if (!side && !blank && k.has("windowring") && openNo == 1 && q.b - q.a > 2.1f) {
          // White lettering on the left pane at Artisan Bakery.
          const float y = 1.47f;
          const auto rim = [&](int i) { return vec3{c + .57f * cosf(i * TAU / 40), y + .57f * sinf(i * TAU / 40), z + .033f}; };
          m.st = S(0xeee9dc, M_PLAIN, .54f);
          for (int i = 0; i < 40; i++) strip(m, rim(i), rim(i + 1), {0, 0, 1}, .018f);
          shopName(m, "Artisan", 4, c, y + .035f, z + .04f, .93f, .27f, 0xeee9dc);
          shopName(m, "BAKERY", 8, c + .11f, y - .16f, z + .04f, .51f, .092f, 0xeee9dc);
        }
        if (!side && !blank && k.has("cellar") && f > .9f) {
          // Jack's, shallow basement lights below the orange panels.
          m.st = S(0x22232b, M_PLAIN, .46f);
          m.bbox({q.a, 0, z}, {q.b, .51f, .012f}, 16);
          m.st = S(0x343744, M_PLAIN, .24f);
          for (int i = 0; i < 3; ++i)
            flatWall(m, q.a + i * W_ / 3 + .036f, q.a + (i + 1) * W_ / 3 - .036f, .065f, .46f, .025f);
          m.st = frame;
          m.box({c, 2.29f, z + .061f}, {.5f * W_, .032f, .022f});
        }
        if (!side && !blank && k.has("coinshop")) {
          // Fitted trays of gold and silver coins in front of the counter.
          m.st = S(0x48392e, M_WOOD, .78f);
          m.box({c, f + .114f, z + .052f}, {R - .035f, .114f, .048f});
          for (int i = -2; i <= 2; ++i) {
            const float cx = c + i * W_ * .18f;
            m.st = S(0xaf9168, M_METAL, .45f);
            m.box({cx, f + .403f, z + .038f}, {.235f, .175f, .029f});
            m.st = S(0x282333, M_PLAIN, .9f);
            m.box({cx, f + .403f, z + .069f}, {.219f, .159f, .004f});
            for (int r = -1; r <= 1; ++r)
              for (int j = -2; j <= 2; ++j) {
                const Finish metal = S((i + r) % 3 ? 0xc8c5bc : 0xd0a354, M_METAL, .32f);
                disc(m, cx + .083f * j, f + .403f + r * .096f, .028f - .005f * r, z + .079f, metal, 10);
              }
          }
          // Talbot Street. Each pair of crossed bars passes through an iron ring.
          m.st = S(0xa0212a, M_PLAIN, .6f);
          for (float y : {f - .027f, tran - .067f})
            m.box({c, y, z + .087f}, {W_ * .5f, .032f, .031f});
          m.st = frame;
          for (int i = 1; i < 5; ++i)
            m.box({q.a + W_ * i / 5, (tran + H) * .5f, z + .04f}, {.022f, (H - tran) * .5f, .036f});
          const float d = z + .141f, y = f + .39f;
          for (float h : {f + .056f, f + .72f}) m.box({c, h, d}, {.5f * W_, .02f, .016f});
          for (float x : {q.a, c, q.b}) m.box({x, y, d}, {.018f, .34f, .016f});
          for (float x : {c - W_ * .25f, c + W_ * .25f}) {
            m.st = frame;
            for (float a : {-.33f, .33f})
              strut(m, {x - W_ * .25f, y - a, d}, {x + W_ * .25f, y + a, d}, .012f, .012f);
            const auto rim = [&](int i) { return vec3{x + .18f * cosf(i * TAU / 20), y + .18f * sinf(i * TAU / 20), d}; };
            for (int i = 0; i < 20; ++i) strut(m, rim(i), rim(i + 1), .012f, .012f);
            disc(m, x, y, .026f, d + .02f, S(0xce995f), 10);
          }
          shopName(m, "COINS . BULLION . PAPER MONEY . JEWELLERY", 10, c, f + .89f, d, W_ * .91f, .14f, 0xf3cd8b, .09f, false);
        }
        if (!side && !blank && k.has("railwindow") && n + 1 == bay.size()) {
          // First & Third. Divided lights above a single large pane, iron railing along the sill.
          if (tran > f && tran < H) {
            m.st = frame;
            for (int i = 1; i < 4; ++i)
              m.box({lerp(q.a, q.b, i * .25f), (H + tran) * .5f, z + .05f}, {.027f, (H - tran) * .5f, .04f});
          }
          m.st = frame;
          m.bbox({q.a, f - .075f, z}, {q.b, f, z + .17f}, 16);
          m.st = S(0x211f24, M_METAL, .49f);
          for (float y : {f + .34f, f + .42f}) m.box({c, y, z + .115f}, {W_ * .5f, .016f, .015f});
          for (int i = 0; i <= 24; ++i) {
            const bool post = i % 12 == 0;
            const float d = post ? .023f : .011f;
            m.box({lerp(q.a, q.b, i / 24.f), f + .21f, z + .115f}, {d, post ? .27f : .21f, d});
          }
        }
        if (setback > .16f) {
          const float sill = k.num("threshold", .014f);
          m.st = S(0x77736c, M_STONE, .9f, 0, .5f);
          m.quad({q.a, sill, .02f}, {q.b, sill, .02f}, {q.b, sill, z}, {q.a, sill, z});
          flatWall(m, q.a, q.b, 0, sill, .02f);
          m.st = boardMat(rgb(k.ink("footc", 0xc5c0b5)));
          m.bbox({q.a, 0, z}, {q.b, f, z + .08f}, 16);
        } else if (showcase) {
          m.st = wall;
          flatWall(m, q.a, q.b, 0, f);
          m.st = pane_;
          for (float x : {q.a, q.b}) {
            const float u = x == q.a ? 0 : .32f, v = .32f - u;
            m.quad({x, f, u}, {x, f, v}, {x, H, v}, {x, H, u});
          }
          m.st = frame;
          for (float y : {f, H}) m.box({c, y, .11f}, {W_ * .5f + .06f, .1f, .29f});
          for (float x : {q.a, q.b}) m.box({x, (f + H) * .5f, .32f}, {.045f, (H - f) * .5f, .04f});
        } else if (foot > .3f && (k.has("stonefoot") || (!k.has("footc") && mat == "brick"))) {
          m.st = k.has("stonefoot") ? S(k.ink("stonefoot", 0x978d81), M_BRICK, .9f, 0, 1) : wall;
          flatWall(m, q.a, q.b, 0, f);
          m.st = S(k.ink("trim", 0xb8b0a0), M_STONE, .8f, 0, .5f);
          m.bbox({q.a - .06f, f - .09f, z}, {q.b + .06f, f, .06f}, 16);
        } else {
          m.st = boardMat(k.has("footc") ? rgb(k.ink("footc", 0)) : blank ? rgb(trim) * .6f : rgb(s.trim) * .8f);
          m.bbox({q.a, 0, z}, {q.b, f, -.03f}, 16 | 4 | 3);
          if (f > .35f && k.has("blocks")) {
            const int rows = std::max(1, (int)roundf((f - .2f) / .24f)), cols = std::max(1, (int)roundf(W_ / .24f));
            const float dx = W_ / cols, dy = (f - .2f) / rows;
            for (int j = 0; j < rows; j++)
              for (int i = 0; i < cols; i++) {
                const float x = q.a + i * dx, y = .15f + j * dy;
                m.st = S((i * 7 + j * 3) % 5 < 2 ? 0x536362 : 0x404948, M_PLAIN, .18f);
                m.bbox({x + .012f, y + .012f, -.03f}, {x + dx - .012f, y + dy - .012f, .005f}, 16);
              }
          } else if (f > .35f)
            for (int i = 0, N = std::max(1, (int)roundf(W_ / 1.2f)); i < N; i++) {  // boards set into it
              const float p = lerp(q.a, q.b, (float)i / N) + .12f, e = lerp(q.a, q.b, (i + 1.f) / N) - .12f;
              if (e - p > .2f) m.bbox({p, .13f, -.03f}, {e, f - .1f, -.012f}, 16);
            }
        }
        m.st = frame;
        const float z0 = showcase ? .32f : z, z1 = z0 + .07f;
        for (float x : {q.a, q.b - .055f}) m.bbox({x, f, z0}, {x + .055f, up, z1}, 28);
        m.bbox({q.a, f, z0}, {q.b, f + .06f, z1}, 19);
        if (rise <= 0) m.bbox({q.a, H - .06f, z0}, {q.b, H, z1}, 19);
        const int N = std::max(1, (int)roundf(W_ / mull));
        for (int i = 1; i < N; i++) {
          const float x = lerp(q.a, q.b, (float)i / N);
          m.bbox({x - .025f, f, z0}, {x + .025f, curve(x), z1}, 28);
        }
        if (tran > f && tran < up) {
          m.bbox({q.a, tran - .035f, z0}, {q.b, tran + .035f, z1}, 19);
          if (k.has("panes") && rise <= 0)
            for (int i = 1, M_ = std::max(2, (int)(W_ / .38f)); i < M_; i++) m.bbox({lerp(q.a, q.b, (float)i / M_) - .012f, tran, z0}, {lerp(q.a, q.b, (float)i / M_) + .012f, H, z0 + .04f}, 28);
        }
        continue;
      }
      // a door, back from the street
      doorA = std::min(doorA, q.a), doorB = std::max(doorB, q.b);
      const bool institute = k.has("institute") && q.k == 'a';
      const bool pair = q.k == 't' || institute;
      const float lw = std::min(W_ - .06f, pair ? 1.75f : q.k == 'a' ? 1.4f : .98f), a = c - lw * .5f, b = c + lw * .5f, z = -deep, head = std::min(up, 2.18f);
      const auto cheek = [&](bool l) {  // from the street back to the door: glass where the window beside it goes on
        const float s0 = l ? q.a : q.b, s1 = l ? a : b;
        const bool win = deep > .5f && W_ > lw + .5f && (l ? n > 0 && bay[n - 1].k == 'w' : n + 1 < bay.size() && bay[n + 1].k == 'w');
        const auto wing = [&](float y0, float y1) {
          if (l) m.quad({s0, y0, 0}, {s1, y0, z}, {s1, y1, z}, {s0, y1, 0});
          else m.quad({s1, y0, z}, {s0, y0, 0}, {s0, y1, 0}, {s1, y1, z});
        };
        m.st = lazer ? S(k.ink("frame", 0x95222c), M_PLAIN, .7f) : wall;
        if (!win) return wing(0, up);
        const float f = std::max(.06f, foot);
        m.st = S(k.has("footc") ? rgb(k.ink("footc", 0)) : rgb(s.trim) * .8f, M_PLAIN, .6f);
        wing(0, f);
        m.st = pane_;
        const float L = sqrtf((s1 - s0) * (s1 - s0) + z * z);
        if (l) m.quadUV({s0, f, 0}, {s1, f, z}, {s1, up, z}, {s0, up, 0}, {u + 5, f, u + 5 + L, up});
        else m.quadUV({s1, f, z}, {s0, f, 0}, {s0, up, 0}, {s1, up, z}, {u + 5, f, u + 5 + L, up});
        m.st = frame;
        m.bbox({l ? s0 + .006f : s0 - .06f, 0, -.07f}, {l ? s0 + .06f : s0 - .006f, up, .005f}, 16 | 4);  // clear of the side of the window next to it
      };
      const bool flush = W_ > lw + .3f && (deep <= .5f || setback > .16f);
      if (flush) {  // glass beside the door
        m.st = wall;
        left(q.a, z, 0, up), right(q.b, z, 0, up);
        glass(q.a, a, 0, up, z), glass(b, q.b, 0, up, z);
        m.st = frame;
        for (float x : {q.a, q.b - .05f}) m.bbox({x, 0, z}, {x + .05f, up, z + .06f}, 28);
      } else
        cheek(true), cheek(false);
      const float ba = flush ? q.a : a, bb = flush ? q.b : b;
      m.st = S(rgb(base) * .8f, M_PLAIN, .9f);
      if (rise <= 0) m.quad({ba, H, z}, {bb, H, z}, {q.b, H, 0}, {q.a, H, 0});
      m.st = S(0x77736c, M_STONE, .9f, 0, .5f);
      const float sill = k.num("threshold", .014f);
      m.quad({q.a, sill, .02f}, {q.b, sill, .02f}, {bb, sill, z}, {ba, sill, z});
      if (sill > .014f) flatWall(m, q.a, q.b, 0, sill, .02f);
      if (rise > 0 && deep > .2f) m.st = S(rgb(base) * .6f, M_PLAIN, .9f), m.quad({ba, H + .02f, z}, {bb, H + .02f, z}, {q.b, H + .02f, -.01f}, {q.a, H + .02f, -.01f});
      glass(a, b, head, H, z);  // over the door
      if (k.has("transomtext") && H > head + .38f) {
        m.st = S(0x273035, M_PLAIN, .45f);
        m.bbox({ba + .09f, head + .07f, z + .02f}, {bb - .09f, H - .07f, z + .11f}, 0);
        const auto text = k.get("transomtext");
        const bool underAwning = k.get("awnk") == "abruzzi";
        shopName(m, text.c_str(), 1, c, underAwning ? head + .17f : (head + H) * .5f, z + .119f, (bb - ba) * .68f, underAwning ? .154f : .19f,
                 k.ink("transomneon", 0xeee7d6), k.has("transomneon") ? .78f : .06f);
      }
      if (q.k == 't' && k.has("surround")) {
        m.st = S(k.ink("surround", 0), M_STONE, .68f);
        for (float x : {q.a, q.b})
          m.bbox({x - .13f, -.2f, -.03f}, {x + .13f, H, .13f}, 0);
        m.bbox({q.a - .13f, H, -.03f}, {q.b + .13f, H + .23f, .13f}, 0);
      }
      const Finish jamb = k.has("doorframe") ? S(k.ink("doorframe", 0), M_PLAIN, .45f) : frame;
      m.st = jamb;
      m.bbox({a, head - .05f, z}, {b, head + .05f, z + .09f}, 19);
      for (float x : {a, b - .06f}) m.bbox({x, 0, z}, {x + .06f, rise > 0 ? curve(x) : H, z + .09f}, 28);
      const int leaves = pair ? 2 : 1;
      for (int i = 0; i < leaves; i++) {
        const float p = lerp(a + .06f, b - .06f, (float)i / leaves) + .01f, e = lerp(a + .06f, b - .06f, (i + 1.f) / leaves) - .01f, y1 = head - .05f;
        if (paintedDoor(q)) {
          m.st = S(k.ink("leaf", 0), M_CARPAINT, .5f);
          m.bbox({p, .02f, z}, {e, y1, z + .05f}, 16 | 4);
          m.st = S(rgb(k.ink("leaf", 0)) * .72f, M_CARPAINT, .5f);
          m.bbox({p + .14f, .2f, z + .05f}, {e - .14f, .85f, z + .056f}, 16);
          glass(p + .14f, e - .14f, 1.02f, y1 - .16f, z + .058f);
        } else {
          glass(p, e, .2f, y1, z + .02f);
          m.st = jamb;
          for (float x : {p, e - .07f}) m.bbox({x, .02f, z}, {x + .07f, y1, z + .05f}, 28);
          m.bbox({p, .02f, z}, {e, .24f, z + .05f}, 19);
          m.bbox({p, y1 - .08f, z}, {e, y1, z + .05f}, 19);
        }
        m.st = S(0xb0b2b0, M_METAL, .3f, 0, .8f);
        const float hx = leaves == 2 ? i ? p + .1f : e - .1f : e - .1f;
        m.bbox({hx - .015f, .92f, z + .05f}, {hx + .015f, 1.3f, z + .1f}, 16);
        if (cubana) {
          m.st = frame;
          for (float x : {p + .33f, e - .33f}) m.box({x, 1.5f, z + .076f}, {.009f, .48f, .01f});
          for (float y : {1.33f, 1.67f}) m.box({c, y, z + .076f}, {.28f, .009f, .01f});
        } else if (rolled) {
          m.st = S(0xced0c9, M_METAL, .35f);
          m.box({c, 1.19f, z + .077f}, {(e - p) * .5f, .039f, .029f});
          flatWall(m, p + .17f, e - .17f, 2.21f, 2.47f, z + .06f);
          shopName(m, "417", 1, c, 2.34f, z + .076f, .42f, .195f, 0x161718);
        } else if (!side && !i && !k.has("balbonis") && !k.has("mexican") && !k.has("reverie")) doorPapers(m, p + .07f, e - .07f, y1, z + (paintedDoor(q) ? .064f : .026f), (uint32_t)seed + openNo, blank);
      }
      if (!side && k.own && k.own->is("corn", "winks")) {
        // A pair of chalkboards flank the entry. The specials change daily.
        for (float x : {q.a - .49f, q.b + .49f}) {
          m.st = jamb;
          m.bbox({x - .32f, .86f, 0}, {x + .32f, 2.12f, .065f}, 16);
          m.st = S(0x23252b, M_PLAIN, .92f);
          flatWall(m, x - .28f, x + .28f, .9f, 2.08f, .072f);
        }
      } else if (!side && !cubana && !lazer && !k.has("reverie")) {  // small things on the wall beside it
        const bool l = n > 0 && !bay[n - 1].open(), g = n + 1 < bay.size() && !bay[n + 1].open();
        if (g || n + 1 == bay.size()) doorGear(m, q.b, 1, H, (uint32_t)seed, g ? bay[n + 1].b - bay[n + 1].a : pier);
        else if (l || !n) doorGear(m, q.a, -1, H, (uint32_t)seed, l ? bay[n - 1].b - bay[n - 1].a : pier);
      }
    }
    if (blank && pane_.param < .055f)  // to let, and paper over the glass here and there
      for (auto &q : bay)
        if (q.k == 'w' && q.b - q.a > 1.5f && H > 2.2f) {
          const float c = (q.a + q.b) * .5f, f = std::max(foot, .06f);
          if (seed & 2) {
            m.st = S(0xa89878, M_PLAIN, .95f);
            for (float x = q.a + .06f; x < q.b - .1f; x += .92f) flatWall(m, x, std::min(x + .9f, q.b - .06f), f + .06f, H - .08f - .13f * ((int)(x * 7) % 3), -.156f);
          }
          m.st = S(seed & 1 ? 0xf0eee6 : 0xb83a2c, M_PLAIN, .6f);
          flatWall(m, c - .6f, c + .6f, 1.25f, 1.95f, -.15f);
          shopName(m, "FOR LEASE", 2, c, 1.68f, -.142f, 1.05f, .36f, seed & 1 ? 0xb83a2c : 0xf0eee6);
          m.st = S(seed & 1 ? 0x4a4a4c : 0xe0dcd0, M_PLAIN, .6f);
          for (float y : {1.38f, 1.31f}) flatWall(m, c - .4f, c + .4f, y, y + .03f, -.144f);
          break;
        }
    // what hangs in the windows: little, and in few of them
    if (!blank && !side && !k.has("tidy")) {
      const float f = std::max(foot, .06f);
      bool lit = strchr("rbdyvn", s.trade) && r.chance(.3f) && (!shopNow || pane_.rough * 32 > 21), bill = r.chance(.4f);
      for (auto &q : bay) {
        if (q.k != 'w' || q.b - q.a < 1.4f || H - f < 1.6f) continue;
        if (lit) lit = false, decal(m, {q.a + .25f, 1.95f, -.15f}, {1.05f, 0, 0}, {0, .40f, 0}, tNeon[neon], .22f);
        else if (bill) bill = false, decal(m, {q.b - .72f, r.r(f + .15f, 1.45f), -.15f}, {.45f, 0, 0}, {0, .62f, 0}, tPosters[r.i(12)]);
      }
    }
    const float raise = raised;
    if (eave > .3f) {
      m.st = S(k.ink("eavec", 0x8a8c8c), M_PLAIN, .6f);
      m.bbox({x0, H + .12f, 0}, {x0 + w, H + .34f, eave}, 16);
      m.st = S(0xd8d6ce, M_PLAIN, .8f);
      m.quad({x0, H + .115f, 0}, {x0 + w, H + .115f, 0}, {x0 + w, H + .115f, eave}, {x0, H + .115f, eave});
    }
    // the sign
    const float l = sx - sw * .5f, e = sx + sw * .5f;
    const vec3 fresh = blank ? rgb(trim) * .75f : rgb(s.bg);
    const float sun = k.own || has("box") ? .06f : .34f * (float)(k.seed >> 9 & 15) / 15;  // bleached by so much
    const vec3 bg = lerp(fresh, vec3{.62f, .60f, .56f} * (.45f + .75f * dot(fresh, vec3{.3f, .59f, .11f})), sun);
    float proud = 0, stand = 0;  // stand: how far out on a canopy the board stands; against the wall behind it one would see the upper half from the street
    if (!band.empty()) {
      proud = .08f;
      m.st = boardMat(rgb(bandc));
      m.bbox({x0, H + .34f, -.02f}, {x0 + w, bandy, .08f}, 16 | (bandy < G ? 0 : 8));
    }
    if (raise > 0) {
      proud = .1f;
      m.st = band.empty() ? wall : S(bandc, M_PLAIN, .6f);
      m.bbox({x0 + .15f, H + .36f, -.02f}, {x0 + w - .15f, G + raise, .1f}, 16);
      m.bbox({x0 + .15f, G, -.5f}, {x0 + w - .15f, G + raise, -.02f}, 32);
      m.st = S(k.ink("crown", 0xd8d4c8), M_PLAIN, .7f);
      m.bbox({x0 + .05f, G + raise, -.6f}, {x0 + w - .05f, G + raise + .28f, .28f}, 0);
    }
    if (board) {
      const bool box = has("box");
      if (eave > .3f && sy > H + .3f) proud += stand = eave - .3f;
      if (sy + sh > G + .02f && k.get("gcor") != "none") proud = std::max(proud, .21f);  // before the ledge, which else runs across the letters
      const float bk = stand > 0 ? stand : -.02f;
      const int open_ = stand > 0 ? 0 : 16;
      proud += (box ? .22f : .05f) + (float)(k.seed >> 5 & 7) * (box ? .02f : .018f);  // no two of one depth
      m.st = box ? S(bg, M_PLAIN, .35f, .06f) : boardMat(bg);
      m.bbox({l, sy, bk}, {e, sy + sh, proud}, open_);
      if (stand > 0)
        for (float x : {l + .2f, e - .25f}) m.bbox({x, H + .34f, stand}, {x + .05f, sy, stand + .05f}, 0);
      m.st = box ? S(0x9a9c9e, M_METAL, .4f, 0, .6f) : S(blank ? bg * .8f : rgb(s.trim) * .85f, M_PLAIN, .6f);
      const float t = box ? .05f : .06f;
      m.bbox({l - .01f, sy - .02f, stand}, {e + .01f, sy + t - .02f, proud + .025f}, open_), m.bbox({l - .01f, sy + sh - t + .02f, stand}, {e + .01f, sy + sh + .02f, proud + .035f}, open_);
      if (!box && !side && k.has("plankboard")) {
        // The restaurant on Richmond has metal letters across three boards.
        for (int i = 0; i < 3; ++i) {
          const float bottom = sy + sh * i / 3;
          m.st = S(bg * (i == 1 ? 1.1f : i ? .94f : .86f), M_WOOD, .78f);
          m.bbox({l, bottom, proud}, {e, bottom + sh / 3 - .009f, proud + .04f}, 16);
        }
        proud += .04f;
      } else if (box)
        for (float x : {l, e - t}) m.bbox({x - .005f, sy, stand}, {x + t + .005f, sy + sh, proud + .02f}, open_ | 12);
      else {  // seams of its sheets, and what holds them
        const int n = std::max(1, (int)roundf((e - l) / 2.4f));
        m.st = S(bg * .45f, M_PLAIN, .8f);
        for (int i = 1; i < n; i++) flatWall(m, lerp(l, e, (float)i / n) - .005f, lerp(l, e, (float)i / n) + .005f, sy + t, sy + sh - t, proud + .003f);
        m.st = S(0x8a8780, M_METAL, .6f, 0, .3f);
        for (int i = 0; i <= n; i++)
          for (float y : {sy + .11f, sy + sh - .11f})
            for (float d : {-.07f, .07f})
              if (const float x = lerp(l, e, (float)i / n) + d; x > l + .03f && x < e - .03f) flatWall(m, x - .011f, x + .011f, y - .011f, y + .011f, proud + .004f);
      }
      if (blank && e - l > 2 && (k.seed >> 13 & 3)) {  // the name of who was here before, under one coat of paint
        static const char *const was[] = {"VARIETY", "SHOE REPAIR", "RADIO & TV", "FURS", "CAMERAS", "DRY GOODS", "TAILOR", "RECORDS", "STATIONERS", "HATS"};
        shopName(m, was[(k.seed * 2654435761u >> 19) % 10], (int)(k.seed >> 19 & 3), sx, sy + sh * .5f, proud + .008f, (e - l) * .8f, sh * .6f, hex(light(hex(bg)) > .35f ? bg * .90f : bg * 1.25f), 0, false);
      }
    }
    const bool marq = has("marquee");
    const float mw = std::min(w - .2f, k.num("mw", 6)), my = std::max(2.9f, k.num("my", 3.1f)), mh = k.num("mh", 1.1f), md = k.num("md", 1.7f), mx = x0 + clampf(k.num("mx", .5f) * w, mw * .5f + .05f, w - mw * .5f - .05f);
    if (marq) {  // a box over the entrance, one can stand on it
      m.st = S(bg, M_PLAIN, .5f);
      m.bbox({mx - mw * .5f, my, 0}, {mx + mw * .5f, my + mh, md}, 16);
      m.st = S(k.ink("mface", 0xf2eee2), M_PLAIN, .5f, k.num("mlit", .10f));
      flatWall(m, mx - mw * .5f + .15f, mx + mw * .5f - .15f, my + .18f, my + mh - .14f, md + .015f);
      m.st = S(0xffe2a8, M_GLOW, .5f, .3f);
      for (int i = 0, N = std::max(2, (int)(mw / 1.1f)); i < N; i++) m.box({mx + mw * ((i + .5f) / N - .5f), my - .01f, md * .5f}, {.1f, .012f, .1f}, 8);
      if (k.has("marqueelights")) {
        m.st = S(0x252329, M_METAL, .5f);
        for (float x : {mx - mw * .41f, mx + mw * .41f}) {
          strut(m, {x, my + mh, md - .12f}, {x, my + mh + 2.4f, 0}, .045f, .045f);
          m.box({x, my + mh + 2.4f, .08f}, {.14f, .16f, .12f});
        }
        for (int j = 0; j < 32; j++) {
          const float x = mx + mw * ((j + .5f) / 32 - .5f);
          m.box({x, my - .07f, md}, {.04f, .07f, .035f});
          m.ball({x, my + mh + .04f, md}, {.06f, .08f, .04f}, 5, 3);
        }
        for (float y : {my - .02f, my + mh + .01f}) m.box({mx, y, md}, {mw * .5f, .036f, .06f});
        m.st = S(0xffedce, M_GLOW, .5f, .52f);
        for (float y : {my + .08f, my + mh - .07f})
          for (int i = 0; i < 40; i++) m.ball({mx + mw * ((i + .5f) / 40 - .5f), y, md + .015f}, {.044f, .044f, .044f}, 5, 3);
      }
      hold(m, {mx - mw * .5f, my, 0}, {mx + mw * .5f, my + mh, md}, SF_METAL);
      shopName(m, s.name, s.font, mx, my + mh * .52f, md + .06f, mw - .6f, mh - .5f, k.ink("mink", 0x1c1c20), .1f);
    }
    // Lazer Quest has its entire emblem on the upper wall.
    const std::string mark = blank || side || lazer ? "" : k.get("mark");
    float tx = sx, tw = sw - .5f;
    const bool words = board || has("letters");
    vec2 inName{};  // where the emblem stands that is part of the name, and its size
    const std::string sub = blank ? "" : k.get("sub");
    const float beside = sub.empty() ? 0 : clampf(k.num("beside", 0), -.8f, .8f);
    const bool below = !sub.empty() && !beside;
    const float cy = sy + sh * (below ? .62f : .5f), hi = sh * (board ? .7f : .95f) * (below ? (board ? .8f : .62f) * (s.font > 3 ? .85f : 1) : 1);
    const float small = tw * fabsf(beside);
    tx -= tw * beside * .5f;
    tw -= small;
    if (const char *at = strchr(s.name, '~'); at && !mark.empty()) {
      const Type &t = tType[s.font];
      const float q = std::min(hi * (1 + t.more), tw / typeW(t, s.name, 1)), gap = t.w['~' - 32] * q;
      inName = {tx - typeW(t, s.name, q) * .5f + typeW(t, std::string(s.name, at - s.name), q) + gap * .5f, gap * (mark == "dollar" ? .5f : .4f)};
    }
    if (!mark.empty()) {
      const float R_ = inName.y > 0 ? std::min(inName.y, sh * .42f) : sh * k.num("marks", .42f), px = k.has("markx") ? x0 + k.num("markx", .5f) * w : l + R_ + .15f, py = k.num("marky", inName.y > 0 ? cy : sy + sh * .5f), z = proud + .03f;
      const Finish ink = S(k.ink("markc", s.fg), M_PLAIN, .5f, .04f);
      const Finish fill = S(k.ink("marki", board ? s.bg : base), M_PLAIN, .5f);
      if (mark == "charcoal") {
        emblem(m, mark, e - .157f * sw, py, R_, z, ink, fill);
        tx -= .121f * sw;
        tw = sw * .57f;
      } else if (mark == "racquets") {
        emblem(m, mark, l + .099f * sw, py, R_, z, ink, fill);
        // On the right of the name the S curls over a tennis ball.
        const float bx = e - .142f * sw, by = py - .241f * sh, rad = .202f * sh;
        disc(m, bx, by, rad, z, ink, 32);
        disc(m, bx, by, rad * .762f, z + .006f, S(0xa69581), 32);
        m.st = ink;
        for (float d : {-1.f, 1.f}) {
          auto seam = [&](int i) {
            const float t = i * .125f - 1;
            return vec3{bx + .633f * rad * t, by + d * rad * (.331f + .192f * t * t), z + .013f};
          };
          for (int i = 0; i < 16; ++i) strip(m, seam(i), seam(i + 1), {0, 0, 1}, .066f * rad);
        }
        tx -= .011f * sw;
        tw = sw * .692f;
      } else {
        emblem(m, mark, inName.y > 0 ? inName.x : px, py, R_, z, ink, fill);
        if (!k.has("markx") && inName.y <= 0) tx += R_ + .05f, tw -= 2 * R_ + .1f;
      }
    }
    if (!blank && words) {
      const float z = k.num("sz", proud + .05f), em = has("box") ? .18f : .05f;
      if (k.has("rim") && board) {
        m.st = S(k.ink("rim", 0), M_PLAIN, .5f, .06f);
        for (float y : {sy - .03f, sy + sh - .05f}) m.bbox({l - .03f, y, stand}, {e + .03f, y + .08f, proud + .05f}, 16);
        for (float x : {l - .03f, e - .05f}) m.bbox({x, sy, stand}, {x + .08f, sy + sh, proud + .05f}, 16 | 12);
      }
      MB o = m;
      if (k.has("tilt")) {
        const float a = k.num("tilt", 0) * PI / 180, c = cosf(a), n = sinf(a);
        mat4 t;
        t.m[0] = c, t.m[1] = n, t.m[4] = -n, t.m[5] = c, t.m[12] = tx - tx * c + cy * n, t.m[13] = cy - tx * n - cy * c;
        o.X = m.X * t;
      }
      if (!side && k.has("sumner") && w > 5) {
        // The older name in silver script stands proud of the slate tiles.
        const float lo = H + .09f, bar = lo + .42f, mid = (bar + G) * .5f;
        m.st = S(0x252729, M_METAL, .46f);
        m.box({sx, lo + .18f, .092f}, {w * .454f, .18f, .102f});
        for (float d : {-1.f, 1.f}) {
          shopName(m, "392", 10, sx + d * w * .364f, lo + .18f, .205f, .42f, .16f, 0xc3a67f, .05f, false);
          m.st = S(0x6a6256, M_METAL, .47f);
          m.box({sx, lo + .18f + d * .18f, .187f}, {w * .458f, .028f, .04f});
        }
        shopName(m, "SUMNER JEWELLERS", 10, sx, lo + .18f, .206f, w * .54f, .243f, 0xd2ba92, .06f, false);
        m.st = S(0x464c4f, M_STONE, .51f);
        for (int i = 0; i < 16; i++)
          for (int j = 0; j < 4; j++)
            flatWall(m, x0 + i*w/16 + .006f, x0 + (i+1)*w/16 - .006f,
                     lerp(bar, G, j*.25f) + .006f, lerp(bar, G, (j+1)*.25f) - .006f, .054f);
        shopName(m, "C.R. Sumner & Sons", 4, sx + .036f, mid - .044f, .074f, w * .82f, 1.14f, 0x17181a, 0, false);
        shopName(m, "C.R. Sumner & Sons", 4, sx, mid, .12f, w * .82f, 1.14f, 0xcfc3b2, .04f, false);
      } else if (!side && k.has("che") && bay.size() == 5 && w > 5) {
        cheRestobar(m,bay,x0,G,H);
      } else if (!side && board && k.has("encore")) {
        encoreBoard(m,sx,cy,z,sw,sh);
      } else if (!side && board && k.has("lefood")) {
        leFood(m, l, sy, sw, sh, z, s.fg);
      } else if (k.has("mexican")) {
        mexicanHouse(m, bay, x0, w, cy, sh, side);
      } else if (!side && k.has("balbonis") && w > 6 && bay.size() == 3) {
        balbonis(m, bay, H, sx, sw, cy, sh);
      } else if (!side && k.has("reverie") && bay.size() == 5) {
        reverie(m, bay[3], H);
      } else if (k.has("songbird") && w > 7 && bay.size() == 5) {
        singingChef(m, bay, H, cy);
      } else if (k.get("awnk") == "abruzzi") {
        shopName(m, "A B R U Z Z I", 10, sx, sy + sh * .624f, z, sw * .66f, sh * .486f, s.fg, em, false);
        shopName(m, "I t a l i a n   I n s p i r e d   C u i s i n e", 8, sx, sy + sh * .253f, z, sw * .64f, sh * .157f, s.fg, em, false);
      } else if (k.has("coinshop")) {
        shopName(m, s.name, s.font, sx, cy, z, .915f * sw, .64f * sh, s.fg, em, false);
      } else if (taverna) {
        // The number breaks the lower rule on both faces of the corner board.
        m.st = S(bg, M_WOOD, .73f);
        m.box({side ? e : l, sy + sh * .5f, .05f}, {.214f, sh * .5f, .144f});
        m.st = S(s.fg, M_PLAIN, .68f, em);
        const float a = l + .043f * sw, b = e - .043f * sw, y = sy + .16f * sh, top = sy + .875f * sh;
        for (float x : {a, b}) flatWall(m, x - .039f, x + .039f, y, top, z);
        flatWall(m, a - .039f, b + .039f, top - .04f, top + .04f, z);
        flatWall(m, a - .039f, sx - .244f * sw, y - .04f, y + .04f, z);
        flatWall(m, sx + .244f * sw, b + .039f, y - .04f, y + .04f, z);
        shopName(m, s.name, s.font, sx, sy + sh * .548f, z + .008f, sw * .775f, sh * .394f, s.fg, em, false);
        shopName(m, "1 3 t h i r t y o n e", 8, sx, y, z + .008f, sw * .445f, sh * .115f, s.fg, em, false);
        m.st = S(0x272329, M_METAL, .49f);
        for (int i = 0; i < 4; ++i) {
          const float x = l + sw * (.14f + i * .24f), h = sy + sh;
          strut(m, {x, h + .12f, 0}, {x, h + .35f, .21f}, .032f, .032f);
          strut(m, {x, h + .35f, .21f}, {x, h + .17f, .49f}, .032f, .032f);
          m.ball({x, h + .13f, .49f}, {.102f, .068f, .102f}, 8, 4);
        }
      } else if (mark == "racquets") {
        shopName(o, s.name, s.font, tx, sy + sh * .665f, z, tw, sh * .383f, s.fg, em, false);
      } else if (!side && board && k.has("roadhouse")) {
        // The small sign above the double doors at number 190.
        shopName(o, "THE", 2, l + .078f * sw, sy + .693f * sh, z, .093f * sw, .18f * sh, 0xeee6d9, em);
        shopName(o, s.name, s.font, l + .338f * sw, cy + .082f * sh, z, .414f * sw, .435f * sh, s.fg, em, false);
        for (int i = 0; i < 2; ++i)
          shopName(o, i ? "EATERY & PATIO" : "LIVE MUSIC", 2, l + .765f * sw, cy + (i ? -.165f : .165f) * sh,
                   z, .37f * sw, .203f * sh, 0xeee6d9, em, false);
      } else if (!side && board && k.has("cobbler")) {
        // The green board has the shop name on the left and a list of repairs on the right.
        const float split = l + sw * .55f, x = (l + split) * .5f;
        shopName(o, s.name, s.font, x, sy + sh * .62f, z, sw * .50f, .77f * sh, s.fg, em, false);
        shopName(o, "YOUR ONE STOP SERVICE SHOP", 8, x, sy + sh * .181f, z + .012f, .47f * sw, .142f * sh, 0xe3e2d6, em, false);
        m.st = S(s.fg);
        flatWall(m, split - .018f, split + .018f, sy + .07f, sy + sh - .05f, proud + .021f);
        const char *service[] = {"SHOE & LEATHER REPAIR", "DRY CLEANING & KEY CUTTING", "WATCH BATTERIES & MORE"};
        for (int i = 0; i < 3; i++) {
          const float y = sy + sh * (.774f - .267f * i);
          m.st = S(s.fg);
          flatWall(m, split + .13f, split + .24f, y - .055f, y + .055f, proud + .021f);
          shopName(o, service[i], 10, (split + e) * .5f + .09f, y, z, sw * .39f, .163f * sh, 0xe3e2d6, em, false);
        }
      } else if (!side && board && k.has("newsstand")) {
        m.st = S(0x1c1b20, M_PLAIN, .68f);
        flatWall(m, l + .082f, e - .082f, sy + .055f, sy + sh * .245f, proud + .013f);
        shopName(o, s.name, s.font, tx + .03f, cy - .036f, z - .018f, tw, hi, 0x201d22, 0, false);
        shopName(o, s.name, s.font, tx, cy, z, tw, hi, s.fg, em, false);
      } else if (!side && k.has("salonname")) {
        shopName(o, "SALON", 9, sx - 1.28f, sy + sh * 1.12f, z + .012f, .74f, sh * .25f, s.fg, em, false);
        shopName(o, s.name, s.font, sx, sy + sh * .48f, z, tw, hi, s.fg, em, false);
      } else if (rolled) {
        shopName(o, "HANGER 18", s.font, sx - .275f * sw, sy + sh * .835f, z + .012f, sw * .40f, sh * .237f, s.fg, em, false);
        shopName(o, "TATTOOS", s.font, sx, sy + sh * .367f, z, sw * .95f, sh * .58f, s.fg, em, false);
      } else if (cubana) {
        // Two colours of plain type. Leave off the emblem.
        shopName(o, "CASA", s.font, sx - .237f * sw, cy, z, .32f * sw, hi * 1.22f, s.fg, em, false);
        shopName(o, "CUBANA", s.font, sx + .158f * sw, cy, z, .48f * sw, hi * 1.22f, 0x153e83, em, false);
      } else if (k.has("fishboard") && sw > 4) {
        for (int j=0;j<2;j++) {
          const float a = sx + (j ? -.164f : -.46f)*sw;
          shopName(o,j ? "L" : "K",s.font,a+.037f*sw,cy,z,.074f*sw,.76f*sh,s.fg,em,false);
          shopName(o,j ? "ANE" : "IPPS",s.font,a+(j ? .161f : .17f)*sw,cy-.057f*sh,z,
                   (j ? .164f : .181f)*sw,.607f*sh,s.fg,em,false);
          shopName(o,j ? "CHIPS" : "FISH &",s.font,sx+.354f*sw,cy+(j ? -.183f : .183f)*sh,
                   z,.214f*sw,sh*.315f,s.fg,em,false);
        }
        kippsFish(o,sx+.16f*sw,cy,z,std::min(.491f*sh,.065f*sw));
      } else if (k.own && k.own->is("corn", "saffron") && !side) {
        shopName(o, s.name, s.font, sx - .106f * sw, cy, z, .49f * sw, hi, s.fg, em, false);
      } else shopName(o, s.name, s.font, tx, cy, z, tw, hi, s.fg, em, sub.empty(), wrapHeight);
      if (mark == "racquets") {
        // Leave room for the handle and the ball on both lines.
        const float x = sx + sw * (k.num("subx", .475f) - .5f);
        const float y = sy + sh * k.num("suby", .3f), h = sh * k.num("subh", .095f);
        for (int i = 0; i < 2; ++i)
          shopName(m, i ? "SHOES, RACQUETS, CLOTHING, STRINGING" : sub.c_str(), 0, x, y - i * sh * .132f,
                   z + .006f, .576f * sw, h, k.ink("subc", s.fg), em, false);
      } else if (beside)
        shopName(o, sub.c_str(), (int)k.num("subf", 2), sx + (beside > 0 ? tw : -tw) * .5f, sy + sh * .35f, z + .006f, std::max(.1f, small - .15f), sh * .38f, k.ink("subc", s.fg), em, false);
      else if (!sub.empty())
        shopName(m, sub.c_str(), (int)k.num("subf", 2), sx + sw * (k.num("subx", .5f) - .5f), sy + sh * k.num("suby", .15f), z + .006f, sw - .4f, sh * k.num("subh", k.num("subf", 2) > 3 ? .19f : .25f), k.ink("subc", s.fg), em);
    }
    if (board && !side && k.has("valance")) {
      // Narrow striped valance just above the lettering at Artisan Bakery.
      const int n = 2 * (int)ceilf(sw / .24f) + 1;
      const float high = sy + sh + .19f;
      for (int i = 0; i < n; i++) {
        m.st = S(i % 2 ? 0xe0d9c7 : 0x242329, M_CLOTH, .9f);
        const float a = l + sw * i / n, b = l + sw * (i + 1) / n;
        m.quad({a, high, .54f}, {b, high, .54f}, {b, high + .13f, 0}, {a, high + .13f, 0});
        flatWall(m, a, b, high - .19f, high, .54f);
      }
    }
    const std::string bs = k.get("bsay", s.name);
    if (!blank && !side && has("blade")) bladeSign(m, x0, w, k, bs, s.font, s.bg, s.fg);
    if (!blank && !side && has("upright")) {  // tall and narrow, out from the wall above the shop
      const float uw = k.num("uw", .8f), uh = k.num("uh", 4), uy = k.num("uy", G + .3f), ux = x0 + clampf(k.num("bx", .08f) * w, .2f, w - .2f);
      m.st = S(k.ink("bbg", s.bg), M_PLAIN, .45f);
      m.bbox({ux - .13f, uy, .15f}, {ux + .13f, uy + uh, .15f + uw}, 0);
      m.st = S(0x2a2b2d, M_METAL, .5f, 0, .4f);
      for (float y : {uy + .3f, uy + uh - .3f}) m.bbox({ux - .03f, y, 0}, {ux + .03f, y + .06f, .16f}, 16);
      hold(m, {ux - .13f, uy, 0}, {ux + .13f, uy + uh, .15f + uw}, SF_METAL);
      for (float q : {-1.f, 1.f})
        if (k.has("stack")) {  // letter over letter
          MB o = acrossWall(m, ux, uy, q, false);
          const Type &t = tType[s.font];
          const float hi = std::min(uh * .86f / std::max<size_t>(1, bs.size()), uw * .79f);
          for (size_t i = 0; i < bs.size(); i++) typeSet(o, t, bs.substr(i, 1), (q > 0 ? -1 : 1) * (.15f + uw * .5f), uh - (uh - hi * bs.size()) * .5f - hi * (i + .5f), .138f, hi, k.ink("bfg", s.fg), .1f);
        } else {
          MB o = acrossWall(m, ux, uy, q, true);
          shopName(o, bs.c_str(), s.font, uh * .5f, (q > 0 ? 1 : -1) * (.15f + uw * .5f), .138f, uh * .83f, uw * .72f, k.ink("bfg", s.fg), .1f);
        }
    }
    // awnings
    const std::string aw = side && !k.has("sideawn") ? "none" : k.get("awn", s.awn > 0 ? "" : "none");
    if (!blank && aw != "none" && !marq) {
      const unsigned c0 = aw == "shop" ? s.bg : aw.empty() ? s.awn : (unsigned)strtoul(aw.c_str(), nullptr, 16);
      const float old = k.own ? .08f : .10f + .30f * (float)(k.seed >> 11 & 7) / 7;  // so far bleached
      const unsigned c = hex(lerp(rgb(c0), vec3{.60f, .58f, .54f} * (.4f + .8f * dot(rgb(c0), vec3{.3f, .59f, .11f})), old));
      const bool stripe = k.has("stripe");
      const float d = k.num("awnd", r.r(.8f, 1.1f)), y1 = k.num("awny", board ? sy - .03f : H + .3f), y0 = std::max(2.2f, y1 - (k.get("awnk") == "abruzzi" ? .245f : .6f));
      const auto cloth = [&](float p, float q) {
        const int n = stripe ? std::max(3, (int)((q - p) / .3f)) : std::max(1, (int)roundf((q - p) / 1.1f));
        const bool lobes = !k.own && (k.seed >> 17 & 3) == 0;
        for (int i = 0; i < n; i++) {
          const float a = lerp(p, q, (float)i / n), b = lerp(p, q, (i + 1.f) / n);
          m.st = S(stripe && i & 1 ? k.ink("stripe", 0xe0dccf) : c, M_CLOTH, .9f);
          if (stripe) m.quad({a, y0, d}, {b, y0, d}, {b, y1, .02f}, {a, y1, .02f});
          else {  // hangs a little between its ribs
            const float x = (a + b) * .5f, g = .004f + .006f * fract1(k.seed * .13f + i * .37f), e = (d + .02f) * .5f, f = (y0 + y1) * .5f;
            m.quad({a, y0, d}, {x, y0 - g * .5f, d}, {x, f - g, e - g}, {a, f, e}), m.quad({x, y0 - g * .5f, d}, {b, y0, d}, {b, f, e}, {x, f - g, e - g});
            m.quad({a, f, e}, {x, f - g, e - g}, {x, y1, .02f}, {a, y1, .02f}), m.quad({x, f - g, e - g}, {b, f, e}, {b, y1, .02f}, {x, y1, .02f});
          }
          if (lobes)
            for (int j = 0, N = std::max(1, (int)roundf((b - a) / .28f)); j < N; j++) {
              const float u = lerp(a, b, (float)j / N), v = lerp(a, b, (j + 1.f) / N), w_ = v - u;
              m.quad({u, y0 - .12f, d}, {v, y0 - .12f, d}, {v, y0, d}, {u, y0, d}), m.quad({u + w_ * .22f, y0 - .19f, d}, {v - w_ * .22f, y0 - .19f, d}, {v, y0 - .12f, d}, {u, y0 - .12f, d});
            }
          else m.quad({a, y0 - .18f, d}, {b, y0 - .18f, d}, {b, y0, d}, {a, y0, d});
        }
        m.st = S(rgb(c) * .8f, M_CLOTH, .9f);
        for (float x : {p, q}) {  // its ends, seen from both sides
          const vec3 A{x, y0, d}, B{x, y1, .02f}, C{x, y0, .02f};
          m.quad(A, C, C, B), m.quad(C, A, B, B);
        }
        m.quad({q, y0, d - .01f}, {p, y0, d - .01f}, {p, y1 - .02f, .02f}, {q, y1 - .02f, .02f});
      };
      const bool each = k.part("awnings", "each"), only = k.part("awnings", "door");
      const std::string kind = k.get("awnk");
      size_t caption = 0;
      const auto roof = [&](float p, float q) {
        hold(m, {p, kind == "key" ? y1 - 1 : y0 - .2f, .02f}, {q, y1, d}, SF_WOOD, false);  // not thin: the camera beside a kerbside car looks past thin things, and stood in the cloth
        if (kind == "abruzzi") {
          // Narrow stripes over a continuous black valance on King Street.
          const int ribs = 2 * int((q - p) / .232f) + 1;
          for (int i = 0; i < ribs; ++i) {
            const float a = lerp(p, q, float(i) / ribs), b = lerp(p, q, float(i + 1) / ribs);
            m.st = S(i & 1 ? k.ink("stripe", 0xffffff) : c, M_CLOTH, .9f);
            m.quad({a, y0, d}, {b, y0, d}, {b, y1, .19f}, {a, y1, .19f});
          }
          m.st = S(c, M_CLOTH, .86f);
          // Give the lining its own depth so it cannot break through the stripes.
          m.quad({q, y0 - .018f, d}, {p, y0 - .018f, d}, {p, y1 - .018f, .19f}, {q, y1 - .018f, .19f});
          for (float x : {p, q})
            m.quad({x, y0, d}, {x, y0 - .018f, d}, {x, y1 - .018f, .19f}, {x, y1, .19f});
          m.box({(p + q) * .5f, y0 - .164f, d}, {(q - p) * .5f, .165f, .018f});
          for (int i = 0; i < 4; ++i) {
            const float x = lerp(p, q, (i + .5f) * .25f);
            shopName(m, "ABRUZZI", 10, x, y0 - .12f, d + .034f, 1.19f, .15f, s.fg, .05f, false);
            shopName(m, "Italian Inspired Cuisine", 8, x, y0 - .249f, d + .034f, 1.16f, .053f, s.fg, .05f, false);
          }
        } else if (kind == "key") {  // the pub's short canopy and the key over its name
          const float x = (p + q) * .5f;
          const unsigned ink = k.ink("awnfg", s.fg);
          const Finish cloth = S(c, M_CLOTH, .87f), paint = S(ink, M_PLAIN, .7f);
          m.st = cloth;
          m.bbox({p, y1 - 1, 0}, {q, y1, d}, 16);
          shopName(m, k.get("awnsay").c_str(), s.font, x, y1 - .76f, d + .02f, q - p - .25f, .3f, ink);
          disc(m, x - .22f, y1 - .39f, .14f, d + .017f, paint);
          disc(m, x - .22f, y1 - .39f, .095f, d + .025f, cloth);
          m.st = paint;
          strip(m, {x - .115f, y1 - .34f, d + .021f}, {x + .36f, y1 - .15f, d + .021f}, {0, 0, 1}, .043f);
          for (float t : {.23f, .31f})
            strip(m, {x + t, y1 - .295f + t * .4f, d + .022f}, {x + t + .045f, y1 - .405f + t * .4f, d + .022f}, {0, 0, 1}, .045f);
          return;
        }
        if (kind == "flat") {  // a slab on two rods
          m.st = S(c, M_PLAIN, .55f);
          m.bbox({p, y1 - .3f, 0}, {q, y1 - .08f, d}, 16);
          m.st = S(0x2a2b2d, M_METAL, .5f, 0, .4f);
          for (float x : {p + .1f, q - .12f}) m.quad({x, y1 - .08f, d - .08f}, {x + .025f, y1 - .08f, d - .08f}, {x + .025f, y1 + .6f, .02f}, {x, y1 + .6f, .02f});
        } else if (kind == "round") {
          const int N = 5, R = std::max(3, (int)((q - p) / .5f));
          const float h = y1 - y0 + .1f;
          const auto at = [&](float x, int i) { const float a = PI * .5f * i / N; return vec3{x, y0 + h * sinf(a), .02f + (d - .02f) * cosf(a)}; };
          for (int j = 0; j < (stripe ? R : 1); j++) {
            const float a = lerp(p, q, stripe ? (float)j / R : 0), b = lerp(p, q, stripe ? (j + 1.f) / R : 1);
            m.st = S(stripe && j & 1 ? k.ink("stripe", 0xe0dccf) : c, M_CLOTH, .85f);
            for (int i = 0; i < N; i++) m.quad(at(a, i), at(b, i), at(b, i + 1), at(a, i + 1));
            m.quad({a, y0 - .3f, d}, {b, y0 - .3f, d}, {b, y0, d}, {a, y0, d});
          }
          m.st = S(rgb(c) * .7f, M_CLOTH, .95f);  // from below
          const auto lining = [&](float x, int i) {
            const vec3 o{x, y0, .02f};
            return o + (at(x, i) - o) * .984f;
          };
          for (int i = 0; i < N; i++) m.quad(lining(q, i), lining(p, i), lining(p, i + 1), lining(q, i + 1));
          m.quad({q, y0 - .3f, d - .01f}, {p, y0 - .3f, d - .01f}, {p, y0, d - .01f}, {q, y0, d - .01f});
          m.st = S(rgb(c) * .8f, M_CLOTH, .9f);
          for (int i = 0; i < N; i++)
            for (float x : {p, q}) {
              const vec3 o{x, y0, .02f};
              m.quad(o, at(x, i), at(x, i + 1), at(x, i + 1)), m.quad(at(x, i), o, at(x, i + 1), at(x, i + 1));
            }
          for (float x : {p, q}) m.quad({x, y0 - .3f, .02f}, {x, y0 - .3f, d}, {x, y0, d}, {x, y0, .02f}), m.quad({x, y0 - .3f, d}, {x, y0 - .3f, .02f}, {x, y0, .02f}, {x, y0, d});
        } else
          cloth(p, q);
        std::string t = k.get("awnsay");
        // Separate captions for a row of awnings, in order along the front.
        if ((each || k.part("awnings", "win")) && t.find(',') != std::string::npos) {
          const size_t end = t.find(',', caption);
          t = t.substr(caption, end - caption);
          caption = end == std::string::npos ? 0 : end + 1;
        }
        if (!t.empty() && kind.empty() && k.has("awnt")) {  // large, on the slope
          const vec3 r{1, 0, 0}, u = norm(vec3{0, y1 - y0, .02f - d}), n = norm(cross(r, u)), c = vec3{(p + q) * .5f, (y0 + y1) * .5f, (d + .02f) * .5f} + n * .03f;
          MB o = m;
          mat4 M = mTrans(c);
          for (int i = 0; i < 3; i++) M.m[i] = (&r.x)[i], M.m[4 + i] = (&u.x)[i], M.m[8 + i] = (&n.x)[i];
          o.X = m.X * M;
          shopName(o, t.c_str(), s.font, 0, 0, 0, q - p - .5f, k.num("awnt", .6f), k.ink("awnfg", s.fg));
        } else if (!t.empty())
          shopName(m, t.c_str(), s.font, (p + q) * .5f, kind == "round" ? y0 - .03f : y0 - .09f, d + .03f, q - p - .2f, kind == "round" ? .34f : .2f, k.ink("awnfg", s.fg));
      };
      if (each || only || k.part("awnings", "win")) {
        for (auto &q : bay)
          if (each ? q.open() : only ? q.open() && q.k != 'w' && q.k != 'g' : q.k == 'w') roof(q.a - .08f, q.b + .08f);
      } else if (k.part("awnings", "centre"))
        roof(x0 + w * .285f, x0 + w * .715f);
      else
        roof(x0 + .1f, x0 + w - .1f);
    } else if ((k.has("lamps") || (!k.own && !blank && !side && !has("box") && (k.seed >> 21 & 3) == 0)) && board)
      for (float q : {.25f, .75f}) {
        const float t = lerp(l, e, q);
        m.st = S(0x1c1f20, M_PLAIN, .5f);
        m.bbox({t - .012f, sy + sh + .12f, 0}, {t + .012f, sy + sh + .145f, .5f}, 16);
        m.st = S(0xffd9a0, M_GLOW, .5f, .16f);
        m.box({t, sy + sh + .09f, .5f}, {.08f, .025f, .06f});
      }
    if (!blank && taverna && !side) {
      m.st = S(0xaaa59d, M_SIDEWALK, .86f);
      const float end = std::min(x0 + w, doorB + .86f);
      m.bbox({x0, -.22f, 0}, {end, .066f, 2.7f}, 16);
      hold(m, {x0, -.22f, 0}, {end, .066f, 2.7f}, SF_CONCRETE, false);
    }
    if (!blank && (taverna ? side : !side)) groundParts(m, k, bay, x0, w, H, proud - stand, s.font, (uint32_t)seed);
    else if (!blank && side && k.has("sidelamps")) wallLamps(m, k, x0, w);
  }
