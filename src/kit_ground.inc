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
    for (float q : {-1.f, 1.f}) {
      MB o = acrossWall(m, bx, by, q, false);
      const float x = -q * (.18f + bw * .5f);
      if (round) {
        disc(o, x, bh * .5f, bw * .5f, .055f, S(k.ink("discblade", 0), M_METAL, .5f), 16);
        disc(o, x, bh * .5f, bw * .46f, .066f, paint, 16);
      }
      // Keep the paint close to the face so its margin survives a view along the street.
      const float width = bw * (round ? .70f : k.has("marqueelights") ? .77f : .80f);
      shopName(o, bs.c_str(), font, x, bh * .5f, round ? .072f : .038f, width, bh * .56f, k.ink("bfg", fg), std::max(.06f, k.num("blit", 0) * 1.6f));
    }
  }
  void groundFloor(MB &m, float x0, float w, float G, const Fascia &s, bool blank, unsigned trim, int seed, float u, int neon, const Dress &k, bool side) {
    Rng r(seed * 31 + 7);
    std::string sign = blank ? k.part("sign", "none") || k.part("sign", "letters") ? "none" : "board" : side && !k.has("sidesign") ? "none" : side ? k.part("sign", "letters") ? "letters" : "board" : k.get("sign", "board");
    if (sign == "none" && !blank && !side && !k.own) sign = "board";  // whoever is in there has a name to show
    const auto has = [&](const char *q) { return ("," + sign + ",").find("," + std::string(q) + ",") != std::string::npos; };
    const bool house = k.get("base") == "wall";
    const unsigned base = house ? wornWall : k.ink("base", trim);
    const std::string mat = house ? wornBrick ? "brick" : "stone" : k.get("gmat", !k.own || strcmp(k.own->get("base"), k.own->get("wall")) ? "stone" : k.own->get("mat", "brick"));  // a front in one colour has one wall
    const Finish wall = groundMat(mat, base), frame = S(k.ink("gframe", 0x1c1f20), M_PLAIN, .45f);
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
    if (named) {  // the look asks for a size, the wall has room for so much: clear of band, canopy, awning and ledge, also for eyes 9 m away on the pavement
      const float cloth = !board && k.get("awn", s.awn > 0 ? "" : "none") != "none" ? k.num("awny", H + .3f) + .03f : 0;
      const float low = std::max({!band.empty() ? H + .36f : board ? 0.f : H + .06f, eave > .3f ? H + .36f + .22f * eave : 0.f, cloth}), ink = board ? 1.f : .8f, high = roof - (board ? 0.f : .04f);
      if (const float c = sy + sh * .5f; c - ink * sh * .5f < low - .01f || c + ink * sh * .5f > high + (board ? .06f : .02f)) {
        sh = std::min(sh, std::max(.34f, high - low) / ink);
        sy = clampf(c, low + ink * sh * .5f, std::max(low + ink * sh * .5f, high - ink * sh * .5f)) - sh * .5f;
      }
    }
    const float sw = std::min(w - .1f, share <= 1 ? share * w : share), sx = x0 + clampf(k.num("sx", .5f) * w, sw * .5f + .05f, w - sw * .5f - .05f);
    std::vector<Bay_> bay = groundPlan(side && k.has("side") ? k.get("side") : k.get("plan", (seed & 3) == 1 ? "win:2,door,win:2" : "win:4,door,win:.8"), x0 + pier, x0 + w - pier, !(k.own && k.own->has(side ? "side" : "plan")) && (seed >> 3 & 1), !side);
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
    if (farView) {  // side by side in one plane: the coarse levels would let layers fight
      const bool b = board && sy + sh < bandy - .02f && sy >= H;
      for (auto &q : bay)
        if (!q.open())
          m.st = wall, flatWall(m, q.a, q.b, 0, H);
        else {
          const float f = q.k == 'w' ? foot : 0;
          m.st = q.k == 'w' ? S(k.ink("footc", s.trim), M_PLAIN, .6f) : frame;
          if (f > .1f) flatWall(m, q.a, q.b, 0, f);
          if (q.k == 'g' || (q.k != 'w' && k.has("leaf"))) m.st = S(k.ink("leaf", 0x9a9c9c), M_PLAIN, .6f), flatWall(m, q.a, q.b, 0, H);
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
        m.st = wall;
        const float bottom = setback > .16f ? 0 : f;
        left(q.a, z, bottom, up), right(q.b, z, bottom, up);
        if (rise <= 0) m.quad({q.a, H, z}, {q.b, H, z}, {q.b, H, 0}, {q.a, H, 0});
        glass(q.a, q.b, f, H, showcase ? .32f : z, true);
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
      const float lw = std::min(W_ - .06f, q.k == 't' ? 1.75f : q.k == 'a' ? 1.4f : .98f), a = c - lw * .5f, b = c + lw * .5f, z = -deep, head = std::min(up, 2.18f);
      const auto cheek = [&](bool l) {  // from the street back to the door: glass where the window beside it goes on
        const float s0 = l ? q.a : q.b, s1 = l ? a : b;
        const bool win = deep > .5f && W_ > lw + .5f && (l ? n > 0 && bay[n - 1].k == 'w' : n + 1 < bay.size() && bay[n + 1].k == 'w');
        const auto wing = [&](float y0, float y1) {
          if (l) m.quad({s0, y0, 0}, {s1, y0, z}, {s1, y1, z}, {s0, y1, 0});
          else m.quad({s1, y0, z}, {s0, y0, 0}, {s0, y1, 0}, {s1, y1, z});
        };
        m.st = wall;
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
        shopName(m, text.c_str(), 1, c, (head + H) * .5f, z + .119f, (bb - ba) * .68f, .19f, 0xeee7d6);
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
      const int leaves = q.k == 't' ? 2 : 1;
      for (int i = 0; i < leaves; i++) {
        const float p = lerp(a + .06f, b - .06f, (float)i / leaves) + .01f, e = lerp(a + .06f, b - .06f, (i + 1.f) / leaves) - .01f, y1 = head - .05f;
        if (k.has("leaf")) {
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
        if (!side && !i) doorPapers(m, p + .07f, e - .07f, y1, z + (k.has("leaf") ? .064f : .026f), (uint32_t)seed + openNo, blank);
      }
      if (!side && k.own && k.own->is("corn", "winks")) {
        // A pair of chalkboards flank the entry. The specials change daily.
        for (float x : {q.a - .49f, q.b + .49f}) {
          m.st = jamb;
          m.bbox({x - .32f, .86f, 0}, {x + .32f, 2.12f, .065f}, 16);
          m.st = S(0x23252b, M_PLAIN, .92f);
          flatWall(m, x - .28f, x + .28f, .9f, 2.08f, .072f);
        }
      } else if (!side) {  // small things on the wall beside it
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
      if (box)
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
    const std::string mark = blank || side ? "" : k.get("mark");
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
      emblem(m, mark, inName.y > 0 ? inName.x : px, py, R_, z, S(k.ink("markc", s.fg), M_PLAIN, .5f, .04f), S(k.ink("marki", board ? s.bg : base), M_PLAIN, .5f));
      if (!k.has("markx") && inName.y <= 0) tx += R_ + .05f, tw -= 2 * R_ + .1f;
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
      if (k.has("fishboard") && sw > 4) {
        // Kipps Lane: a fish separates the street name and the two short lines.
        shopName(o, "KIPPS LANE", s.font, sx - sw * .18f, cy, z, sw * .55f, sh * .60f, s.fg, em, false);
        for (int j = 0; j < 2; ++j)
          shopName(o, j ? "CHIPS" : "FISH &", s.font, sx + sw * .354f, cy + (j ? -.193f : .193f) * sh, z, sw * .214f, sh * .305f, s.fg, em, false);
        const float x = sx + .17f * sw, r = std::min(.33f * sh, .05f * sw);
        m.st = S(0x266c68, M_PLAIN, .5f, .07f);
        for (int j = 0; j < 10; ++j) {
          const auto pt = [&](int i, float a) {
            return vec3{x - .14f * r - .81f * r * cosf(PI * i / 10), cy + a * .58f * r * sinf(PI * i / 10), z};
          };
          m.quad(pt(j, -1), pt(j + 1, -1), pt(j + 1, 1), pt(j, 1));
        }
        m.quad({x + r * .48f, cy, z + .01f}, {x + r, cy - r * .51f, z + .01f},
               {x + r, cy + r * .51f, z + .01f}, {x + r * .48f, cy, z + .01f});
        disc(m, x - r * .61f, cy + r * .12f, r * .121f, z + .014f, S(0xf1eee0), 10);
      } else if (k.own && k.own->is("corn", "saffron") && !side) {
        shopName(o, s.name, s.font, sx - .106f * sw, cy, z, .49f * sw, hi, s.fg, em, false);
      } else shopName(o, s.name, s.font, tx, cy, z, tw, hi, s.fg, em, sub.empty());
      if (beside)
        shopName(o, sub.c_str(), (int)k.num("subf", 2), sx + (beside > 0 ? tw : -tw) * .5f, sy + sh * .35f, z + .006f, std::max(.1f, small - .15f), sh * .38f, k.ink("subc", s.fg), em, false);
      else if (!sub.empty())
        shopName(m, sub.c_str(), (int)k.num("subf", 2), sx + sw * (k.num("subx", .5f) - .5f), sy + sh * k.num("suby", .15f), z + .006f, sw - .4f, sh * (k.num("subf", 2) > 3 ? .19f : .25f), k.ink("subc", s.fg), em);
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
      const float d = k.num("awnd", r.r(.8f, 1.1f)), y1 = k.num("awny", board ? sy - .03f : H + .3f), y0 = std::max(2.2f, y1 - .6f);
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
        if (kind == "key") {  // the pub's short canopy and the key over its name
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
    if (!blank && !side) groundParts(m, k, bay, x0, w, H, proud - stand, s.font, (uint32_t)seed);
    else if (!blank && side && k.has("sidelamps")) wallLamps(m, k, x0, w);
  }
