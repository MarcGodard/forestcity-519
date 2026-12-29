  // ---- the roadside of a city pack as one knows it from driving: signs over the 401, high masts, noise walls, road works on Wellington, the signal bridge on
  // Dundas, big stores and halls of other faiths. Hooks: townTile, townFences, townBlock, townKnown. Heights here are of the world, not above the ground. ----
  static bool clearOfRoads(vec2 q, float room) {  // no road, whatever its height, within room of it
    if (q.x < gTown.x0 || q.y < gTown.z0 || q.x >= gTown.x1 || q.y >= gTown.z1) return false;
    for (int id : gTown.roadsIn[(size_t)gTown.iz(q.y) * gTown.nx + gTown.ix(q.x)]) {
      const TownRoad &r = gTown.road[id];
      for (size_t i = 1; i < r.p.size(); i++) {
        const vec3 a = flat(r.p[i - 1]), e = flat(r.p[i]) - a, w = vec3{q.x, 0, q.y} - a;
        if (len(w - e * clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1)) < r.hw + room) return false;
      }
    }
    return true;
  }
  static bool clearOfHouses(vec2 q, float room) {
    return gTown.get(gTown.ix(q.x), gTown.iz(q.y)).clearOfHouses(q, room);
  }
  static bool named(const TownRoad &r, const char *s) { return !strncmp(gTown.text(r.name), s, strlen(s)); }
  static bool hereIn(const TownTile &t, vec3 q) { return q.x >= t.x0 && q.z >= t.z0 && q.x < t.x0 + Town::T && q.z < t.z0 + Town::T; }

  // ---- signs over the road ----
  // A line of a board: "~" before it for a small one, "#402 " for that shield before it, a tab before what stands at the right end.
  struct RoadBoard {
    const char *tab;      // number of the exit
    int shield;           // of the highway it leads to; below 0 of a county road; 1 is the H of a hospital
    const char *line[5];
    char arrow;           // r: up and to the right, u: straight on, 1 to 3: that many down, onto lanes
    bool foot;            // an arrow on yellow
  };
  struct RoadSign {
    float x, z, back;  // the fork it speaks of, and how far before it, along the road
    char kind;         // c: an arm from the right, s: across this side, b: across both, g: on posts beside the road
    std::vector<RoadBoard> on, other;  // other: for those who come the other way, kind b
  };
  static const std::vector<RoadSign> &roadSigns() {
    static const RoadBoard W{nullptr, 401, {"WEST / OUEST", "Windsor"}, 'r', true}, E{nullptr, 401, {"EAST / EST", "Toronto"}, 'r', true}, H{nullptr, 1, {}, 0};
    static const RoadBoard on401{nullptr, 401, {"EAST / EST", "Toronto"}, '2'}, off401{nullptr, 401, {"WEST / OUEST", "Windsor"}, '2'};
    static const std::vector<RoadSign> all = {
        // the 401, coming from Windsor
        {-1007, 12653, 1000, 'g', {{"180", 0, {"Wonderland Road", "London", "1 km"}, 0}}},
        {-1007, 12653, 45, 'g', {{"180", 0, {"Wonderland", "Road"}, 'r'}}},
        {2697, 7198, 950, 'g', {{"186", 0, {"Wellington Road", "London", "~Downtown / Centre-ville", "1 km"}, 0}, H}},
        {2697, 7198, 45, 's', {on401, {nullptr, 0, {"Wellington Road", "~London", "~Downtown / Centre-ville"}, '1', true}, H}},
        {5266, 5384, 1000, 'g', {{"189", 0, {"Highbury Avenue", "London", "St. Thomas", "1 km"}, 0}}},
        {5266, 5384, 45, 's', {on401, {nullptr, 0, {"Highbury", "Avenue"}, '1', true}}},
        {9571, 4586, 950, 'g', {{"194", 0, {"Veterans Memorial", "Parkway", "1 km"}, 0}}},
        {9571, 4586, 45, 'g', {{nullptr, 0, {"Veterans Memorial", "Parkway"}, 'r'}}},
        {11421, 4238, 970, 'g', {{"195", -74, {"Westchester", "Bourne", "Nilestown", "Belmont", "1 km"}, 0}}},
        {11421, 4238, 45, 'g', {{nullptr, -74, {"Westchester", "Bourne"}, 'r'}}},
        // and from Toronto
        {10688, 4408, 950, 'g', {{"194", 0, {"Veterans Memorial", "Parkway", "1 km"}, 0}}},
        {10688, 4408, 45, 'g', {{nullptr, 0, {"Veterans Memorial", "Parkway"}, 'r'}}},
        {6223, 5081, 1000, 'g', {{"189", 0, {"Highbury Avenue", "London", "St. Thomas", "1 km"}, 0}}},
        {6223, 5081, 60, 's', {{nullptr, 0, {"Exeter Road\t2.5 km", "Wellington Road\t3.2 km", "#402 WEST / OUEST\t6.0 km"}, 0}, {nullptr, 0, {"Highbury Ave.", "~St. Thomas"}, '1', true}}},
        {3866, 5914, 620, 'g', {{"187", 0, {"Exeter Road", "600 m"}, 0}}},
        {3866, 5914, 45, 's', {{nullptr, 0, {"Wellington Road\t700 m", "#402 WEST / OUEST\t3.4 km"}, 0}, {nullptr, 0, {"Exeter", "Road"}, '1', true}}},
        {3364, 6399, 45, 's', {off401, {nullptr, 0, {"Wellington Road", "~London", "~Downtown / Centre-ville"}, '1', true}}},
        {1596, 8429, 1700, 's', {{nullptr, 401, {"WEST / OUEST", "Windsor", "2 km"}, 0}, {nullptr, 402, {"WEST / OUEST", "Sarnia", "2 km"}, 0}}},
        {1596, 8429, 60, 's', {off401, {nullptr, 402, {"WEST / OUEST", "Sarnia"}, '1', true}}},
        {-353, 11517, 1000, 'g', {{"180", 0, {"Wonderland Road", "London", "1 km"}, 0}}},
        {-353, 11517, 45, 'g', {{nullptr, 0, {"Wonderland", "Road"}, 'r'}}},
        // Wellington before the 401, and Highbury
        {2788, 6532, 430, 'c', {{nullptr, 401, {"Windsor", "Toronto", "400 m"}, 0}}},
        {2788, 6532, 40, 'c', {W}},
        {3065, 6831, 30, 'c', {E}},
        {3228, 7111, 40, 'c', {E}},
        {3038, 6771, 25, 'c', {W}},
        {5461, 4833, 40, 'c', {W}},
    };
    return all;
  }
  struct RoadFrame {  // where one of them stands
    vec3 p, d;        // on the middle of that side, and the way they drive there
    std::vector<float> post;  // to the right of p
    float hw, a, b;   // the beam, from a to b
    float left = 0;   // middle of the other side
    float wide = 0;   // kind g
    const RoadSign *s;
  };
  struct RoadGore {  // the number of an exit on a post where the ramp parts
    vec3 p, d;
    const char *no;
  };
  struct Roadside {
    std::vector<RoadFrame> frame;
    std::vector<RoadGore> gore;
    std::vector<vec3> mast;
  };
  static bool backAlong(int id, float back, vec3 &p, vec3 &d, int &on) {  // from the end of a road against its traffic
    for (int hop = 0; hop < 30; hop++) {
      const TownRoad &r = gTown.road[id];
      for (size_t i = r.p.size() - 1; i > 0; i--) {
        const vec3 e = r.p[i] - r.p[i - 1];
        const float l = len(flat(e));
        if (l >= back && l > .01f) {
          p = gTown.up(r.p[i] - e * (back / l)), d = norm(flat(e)), on = id;
          return true;
        }
        back -= l;
      }
      int next = -1;
      for (size_t q = 0; q < gTown.road.size() && next < 0; q++)
        if (const TownRoad &o = gTown.road[q]; o.n1 == r.n0 && !o.back && o.rank == r.rank && !strncmp(gTown.text(o.name), gTown.text(r.name), 10)) next = (int)q;
      if (next < 0) return false;
      id = next;
    }
    return false;
  }
  static float postAt(vec3 p, vec3 right, float from, float to, float room) {  // first place to stand between the two, best on grass; 0: none
    for (int pass = 0; pass < 2; pass++)
      for (float o = from; o <= to; o += .25f) {
        const vec2 q{p.x + right.x * o, p.z + right.z * o};
        const TownClass k = gTown.at(q.x, q.y);
        if (k != TC_WATER && k != TC_HARD && (pass || !Town::low(k)) && clearOfRoads(q, room) && clearOfHouses(q, 1)) return o;
      }
    return 0;
  }
  static const Roadside &roadside() {
    static const Roadside all = [] {
      Roadside o;
      for (auto &s : roadSigns()) {
        int in = -1;
        float bd = 15;
        for (size_t i = 0; i < gTown.road.size(); i++) {
          const TownRoad &r = gTown.road[i];
          if (r.back || r.rank == 1 || r.rank > 2 || r.p.size() < 2 || !*gTown.text(r.name)) continue;
          if (const float d = len(vec2{r.p.back().x - s.x, r.p.back().z - s.z}); d < bd) bd = d, in = (int)i;
        }
        bool up = false;
        for (float more = 0; in >= 0 && more < 90; more += 6) {
          RoadFrame f;
          int on;
          f.s = &s;
          if (!backAlong(in, s.back + more, f.p, f.d, on)) break;
          f.hw = gTown.road[on].hw;
          const vec3 right{-f.d.z, 0, f.d.x}, left = right * -1.f;
          if (s.kind == 'g') {
            f.wide = boardSize(s.on[0]).x;
            const float R = postAt(f.p, right, f.hw + 5, f.hw + 14, .8f);
            const vec3 far_ = f.p + right * (R + f.wide);
            if (R <= 0 || !clearOfRoads({far_.x, far_.z}, .8f) || !clearOfHouses({far_.x, far_.z}, 1)) continue;
            f.post = {R}, f.a = R, f.b = R + f.wide;
            o.frame.push_back(f);
            up = true;
            break;
          }
          const float R = postAt(f.p, right, f.hw + 1.8f, f.hw + 9, .8f);
          if (R <= 0) continue;
          f.post = {R};
          if (s.kind != 'c') {
            float M = 0;
            for (auto &q : gTown.sides.middle)  // on the wall in the middle
              for (size_t i = 0; i + 1 < q.p.size(); i++)
                if (q.wall[i]) {
                  const vec2 u = q.p[i] - vec2{f.p.x, f.p.z}, v = q.p[i + 1] - vec2{f.p.x, f.p.z};
                  const float a = u.x * f.d.x + u.y * f.d.z, b = v.x * f.d.x + v.y * f.d.z;
                  if ((a < 0) != (b < 0) && len(u) < 40) M = fabsf((u + (v - u) * (a / (a - b))).x * left.x + (u + (v - u) * (a / (a - b))).y * left.z);
                }
            if (M <= 0) M = postAt(f.p, left, f.hw + .7f, f.hw + 7, .4f);
            if (M <= 0) continue;
            f.post.push_back(-M);
            if (s.kind == 'b') {
              float at = 0;  // over the other side
              for (float k = M; k < 50 && !at; k += .5f)
                if (!clearOfRoads({f.p.x + left.x * k, f.p.z + left.z * k}, 0)) at = k;
              const float L = at > 0 ? postAt(f.p, left, at + 1, at + 26, .8f) : 0;
              if (L <= 0) continue;
              f.post.push_back(-L), f.left = -(at + f.hw);
            }
          }
          f.b = R, f.a = s.kind == 'c' ? std::min(0.f, f.hw - 6.4f) : f.post.back();
          o.frame.push_back(f);
          up = true;
          break;
        }
        if (!up && getenv("GRIDLOCK_SHOTS")) fprintf(stderr, "road sign for %.0f %.0f: %s\n", s.x, s.z, in < 0 ? "no road ends there" : "nowhere to stand");
        if (in < 0) continue;
        const char *no = nullptr;
        if (s.back > 100 || named(gTown.road[in], "HIGHWAY 402")) continue;
        for (auto &q : roadSigns())
          if (q.x == s.x && q.z == s.z && q.on[0].tab) no = q.on[0].tab;
        if (!no) continue;
        const TownRoad *ramp = nullptr, *main = nullptr;
        for (auto &r : gTown.road)
          if (r.n0 == gTown.road[in].n1 && !r.back) (r.rank == 1 ? ramp : main) = &r;
        if (!ramp || !main) continue;
        bool set = false;
        for (size_t i = 1; i < ramp->p.size() && !set; i++) {
          const vec3 a = ramp->p[i - 1], e = ramp->p[i] - a;
          for (float t = 0, l = len(flat(e)); t < l && !set; t += 3) {
            const vec3 q = a + e * (t / l), d = norm(flat(e));
            float bd = 1e9f;
            vec3 to{};
            for (size_t k = 1; k < main->p.size(); k++) {
              const vec3 b = flat(main->p[k - 1]), g = flat(main->p[k]) - b, w = flat(q) - b, c = b + g * clampf(dot(w, g) / std::max(.01f, dot(g, g)), 0, 1);
              if (const float m = len(flat(q) - c); m < bd) bd = m, to = c;
            }
            const float gap = bd - ramp->hw - main->hw;
            if (gap < 3 || gap > 12) continue;
            const vec3 c = flat(q) + norm(to - flat(q)) * (ramp->hw + gap * .5f);
            if (!clearOfRoads({c.x, c.z}, 1.1f)) continue;
            o.gore.push_back({{c.x, gTown.lift(c), c.z}, d, no});
            set = true;
          }
        }
      }
      // High masts beside the 401 where roads join it: one every so many metres of its way across the map, those of the two sides between each other.
      for (auto &r : gTown.road) {
        if (r.back || r.rank || !named(r, "HIGHWAY 401")) continue;
        for (size_t i = 1; i < r.p.size(); i++) {
          const vec3 a = r.p[i - 1], e = r.p[i] - a;
          const float l = len(flat(e)), W = 125;
          if (l < .1f) continue;
          const float east = e.x > 0 ? 0 : W * .5f;
          for (float k = ceilf((std::min(a.x, a.x + e.x) - east) / W) * W + east; k < std::max(a.x, a.x + e.x); k += W) {
            if (!((k > 1500 && k < 6400) || (k > 9200 && k < 11000))) continue;
            const vec3 q = a + e * ((k - a.x) / e.x), d = norm(flat(e)), right{-d.z, 0, d.x};
            for (float off = r.hw + 8; off < r.hw + 26; off += 1.5f) {
              const vec2 c{q.x + right.x * off, q.z + right.z * off};
              const TownClass w = gTown.at(c.x, c.y);
              if (Town::low(w) || w == TC_WATER || !clearOfRoads(c, 3) || !clearOfHouses(c, 4)) continue;
              o.mast.push_back({c.x, gTown.lift(c.x, c.y), c.y});
              break;
            }
          }
        }
      }
      return o;
    }();
    return all;
  }
  // Lattice beam between two points on the frame X, along z: h high and w deep, its underside at y.
  void latticeBeam(const mat4 &X, float z0, float z1, float y, float h, float w, Finish f, bool fine) {
    MB m = mb();
    m.X = X;
    m.st = f;
    const float k = fine ? .055f : .09f;
    for (float x : {-w * .5f, w * .5f})
      for (float u : {y, y + h}) m.bbox({x - k, u - k, z0}, {x + k, u + k, z1});
    if (!fine) return;
    const int n = std::max(2, (int)roundf((z1 - z0) / 1.6f));
    const auto at = [&](int i) { return lerp(z0, z1, (float)i / n); };
    for (float x : {-w * .5f, w * .5f})
      for (int i = 0; i <= n; i++) {
        m.cyl({x, y, at(i)}, {x, y + h, at(i)}, .035f, .035f, 4, false);
        if (i < n) m.cyl({x, i & 1 ? y : y + h, at(i)}, {x, i & 1 ? y + h : y, at(i + 1)}, .03f, .03f, 4, false);
      }
    for (float u : {y, y + h})
      for (int i = 0; i <= n; i++) m.cyl({-w * .5f, u, at(i)}, {w * .5f, u, at(i)}, .03f, .03f, 4, false);
  }
  static void roadArrow(MB &m, float x, float y, float s, char way, unsigned ink) {  // s: how high it is, its middle at x, y
    const float c = way == 'r' ? .7071f : way == 'd' ? -1 : 1, k = way == 'r' ? .7071f : 0;
    const auto P = [&](float a, float b) { return vec3{x + a * c + b * k, y - a * k + b * c, .09f}; };  // b: the way it points
    m.st = S(ink, M_PLAIN, .5f, .12f);
    m.quad(P(-s * .07f, -s * .5f), P(s * .07f, -s * .5f), P(s * .07f, s * .4f), P(-s * .07f, s * .4f));
    for (float q : {-1.f, 1.f}) {  // barbs that lie back
      const vec3 a = P(0, s * .5f), b = P(q * s * .34f, s * .08f), d = P(q * s * .30f, -s * .06f), e = P(0, s * .28f);
      q > 0 ? m.quad(a, e, d, b) : m.quad(a, b, d, e);
    }
  }
  void roadShield(MB &m, float x, float y, float h, int no, bool fine) {  // of the province with its crown; below 0 the one of a county
    const vec2 crown[] = {{-.42f, .26f}, {-.44f, -.08f}, {-.30f, -.36f}, {0, -.5f}, {.30f, -.36f}, {.44f, -.08f}, {.42f, .26f}, {0, .30f}}, county[] = {{-.46f, .42f}, {-.40f, 0}, {-.33f, -.42f}, {0, -.42f}, {.33f, -.42f}, {.40f, 0}, {.46f, .42f}, {0, .42f}};
    const vec2 *o = no < 0 ? county : crown;
    for (int k = 0; k < 2; k++) {
      m.st = S(k ? 0xf0f0ea : 0x16181a, M_PLAIN, .5f, k ? .1f : 0);
      const float s = h * (k ? .93f : 1), z = k ? .10f : .085f;
      for (int i = 0; i < 8; i++) {
        const vec2 a = o[i] * s, b = o[(i + 1) % 8] * s;
        m.quad({x, y, z}, {x + a.x, y + a.y, z}, {x + b.x, y + b.y, z}, {x + b.x, y + b.y, z});
      }
      if (no > 0)
        for (int i = -2; i < 3; i++) {  // five points
          const float cx = x + i * .19f * s, w = .085f * s, y0 = y + .24f * s, y1 = y + (.50f - .03f * abs(i)) * s;
          m.quad({cx - w, y0, z}, {cx + w, y0, z}, {cx + w * .8f, y1, z}, {cx - w * .8f, y1, z});
        }
    }
    if (fine) typeSet(m, tType[0], fmt("%d", abs(no)), x, y - h * .06f, .115f, h * (no < 0 ? .52f : .42f), 0x141416, .05f);
  }
  // One board on a wall frame: its middle at x, its lower edge at y. Returns how wide it is.
  struct RoadLine {
    std::string l, r;
    int shield = 0;
    float h;
    float w() const { return typeW(tType[8], l, h) + (r.empty() ? 0 : typeW(tType[8], r, h) + .7f) + (shield ? h * 1.25f : 0); }
  };
  static std::vector<RoadLine> boardLines(const RoadBoard &b) {
    std::vector<RoadLine> o;
    for (const char *q : b.line) {
      if (!q) continue;
      RoadLine n;
      n.h = 1.02f;  // of the line; the letters are half as high
      if (*q == '~') n.h = .72f, q++;
      if (*q == '#') n.shield = atoi(q + 1), q = strchr(q, ' ') + 1;
      if (const char *t = strchr(q, '\t'))
        n.l.assign(q, t), n.r = t + 1;
      else
        n.l = q;
      o.push_back(n);
    }
    return o;
  }
  static vec2 boardSize(const RoadBoard &b) {
    if (b.shield == 1) return {1.2f, 1.2f};
    float w = 0, h = 0;
    for (auto &q : boardLines(b)) w = std::max(w, q.w()), h += q.h * .72f;
    const bool down = b.arrow >= '1' && b.arrow <= '3';
    return {w + .8f + (b.shield ? 1.6f : 0) + (b.arrow == 'r' || b.arrow == 'u' ? (b.foot ? 0 : 1.3f) : 0), std::max(b.shield ? 1.9f : 1.5f, .55f + h) + (b.foot ? .62f : down ? .6f : 0)};
  }
  void roadBoard(MB &m, const RoadBoard &b, float x, float y, bool fine) {
    const vec2 s = boardSize(b);
    const unsigned green = gTown.ink("street_sign", 0x0c5c3a), white = 0xf0f0ea;
    const bool down = b.arrow >= '1' && b.arrow <= '3';
    const float x0 = x - s.x * .5f, x1 = x + s.x * .5f, y1 = y + s.y, strip = b.foot ? .62f : 0, low = y + strip;
    m.st = S(white, M_PLAIN, .5f, .1f);
    m.bbox({x0, y, 0}, {x1, y1, .05f});
    if (b.shield == 1) {
      m.st = S(0x1c4f9c, M_PLAIN, .5f, .1f);
      m.bbox({x0 + .05f, y + .05f, .05f}, {x1 - .05f, y1 - .05f, .075f}, 16);
      if (fine) typeSet(m, tType[0], "H", x, y + s.y * .5f, .09f, .95f, white, .12f);
      return;
    }
    m.st = S(green, M_PLAIN, .5f, .1f);
    m.bbox({x0 + .06f, low + .06f, .05f}, {x1 - .06f, y1 - .06f, .075f}, 16);
    if (b.foot) {
      m.st = S(0xe8b818, M_PLAIN, .5f, .1f);
      m.bbox({x0 + .06f, y + .06f, .05f}, {x1 - .06f, low, .075f}, 16);
    }
    if (down)
      for (int i = 0, n = b.arrow - '0'; i < n; i++) roadArrow(m, x0 + s.x * (i + .5f) / n, y + .34f, .48f, 'd', b.foot ? 0x18181a : white);
    else if (b.foot)
      roadArrow(m, x, y + .33f, .56f, b.arrow, 0x18181a);
    if (b.tab) {
      const float w = 1.7f;
      m.st = S(white, M_PLAIN, .5f, .1f);
      m.bbox({x1 - w, y1 + .02f, 0}, {x1, y1 + .80f, .05f});
      m.st = S(green, M_PLAIN, .5f, .1f);
      m.bbox({x1 - w + .05f, y1 + .07f, .05f}, {x1 - .05f, y1 + .75f, .075f}, 16);
      if (fine) typeSet(m, tType[8], b.tab, x1 - w * .5f, y1 + .41f, .09f, .98f, white, .12f);
    }
    float l = x0 + .4f, r = x1 - .4f;
    const float bot = down && !b.foot ? low + .5f : low;
    const std::vector<RoadLine> lines = boardLines(b);
    if (b.shield) roadShield(m, l + .62f, lines.size() > 3 ? y1 - 1.05f : (bot + y1) * .5f, 1.35f, b.shield, fine), l += 1.6f;
    if (!b.foot && (b.arrow == 'r' || b.arrow == 'u')) roadArrow(m, r - .45f, low + s.y * .42f, 1.15f, b.arrow, white), r -= 1.3f;
    if (!fine) {  // from afar the words are pale bars
      m.st = S(lerp(rgb(green), rgb(white), .5f), M_PLAIN, .5f, .1f);
    }
    float h = 0;
    for (auto &q : lines) h += q.h * .72f;
    float at = (bot + y1) * .5f + h * .5f;
    for (auto &q : lines) {
      const float cy = at - q.h * .36f, w = q.w();
      at -= q.h * .72f;
      if (!fine) {
        m.quad({(l + r - w) * .5f, cy - q.h * .13f, .09f}, {(l + r + w) * .5f, cy - q.h * .13f, .09f}, {(l + r + w) * .5f, cy + q.h * .13f, .09f}, {(l + r - w) * .5f, cy + q.h * .13f, .09f});
        continue;
      }
      if (q.r.empty() && !q.shield) {
        typeSet(m, tType[8], q.l, (l + r) * .5f, cy, .09f, q.h, white, .12f);
        continue;
      }
      float a = l;
      if (q.shield) roadShield(m, a + q.h * .42f, cy, q.h * .72f, q.shield, fine), a += q.h * 1.25f;
      typeSet(m, tType[8], q.l, a + typeW(tType[8], q.l, q.h) * .5f, cy, .09f, q.h, white, .12f);
      if (!q.r.empty()) typeSet(m, tType[8], q.r, r - typeW(tType[8], q.r, q.h) * .5f, cy, .09f, q.h, white, .12f);
    }
  }
  void townFrames(const TownTile &t, bool fine) {
    const Finish G = S(0xaeb4b6, M_METAL, .5f, 0, .4f);
    for (auto &f : roadside().frame) {
      if (!hereIn(t, f.p)) continue;
      const vec3 right{-f.d.z, 0, f.d.x};
      const float yaw = atan2f(-f.d.z, -f.d.x), Y = 6.35f, H = 1.15f;
      const mat4 X = mAt(f.p, yaw);  // +x: to those who arrive, -z: to their right
      if (f.s->kind == 'g') {  // beside the road on posts of wood
        const vec3 at = f.p + right * f.post[0];
        const mat4 Y = mAt({at.x, gTown.lift(at) + CURB, at.z}, yaw);
        MB m = on(Y, {0, 2.1f, 0}, {1, 0, 0});
        const vec2 s = boardSize(f.s->on[0]);
        roadBoard(m, f.s->on[0], s.x * .5f, 0, fine);
        if (f.s->on.size() > 1) roadBoard(m, f.s->on[1], .6f, s.y + .1f, fine);
        const int n = s.x > 5 ? 3 : 2;
        for (int i = 0; i < n; i++) {
          const float z = -s.x * (i + .5f) / n;
          const vec3 q = at + right * -z;
          const float g = gTown.lift(q) - gTown.lift(at);
          lump(Y, {-.2f, std::min(g, 0.f) - .5f, z - .08f}, {-.02f, 2.1f + s.y * .9f, z + .08f}, S(0x6a5f52, M_WOOD, .9f));
          if (fine) solid(SOL_CYL, q, {.12f, 0, .12f}, 0, gTown.lift(q) - .3f, gTown.lift(q) + 4, gTown.lift(q) + 4, SF_WOOD, true);
        }
        continue;
      }
      for (float o : f.post) {
        const vec3 q = f.p + right * o;
        const float g = gTown.lift(q), foot = std::min(g, f.p.y) - .5f;
        lump(X, {-.24f, foot - f.p.y, -o - .24f}, {.24f, Y + H + .35f, -o + .24f}, G);
        if (!fine) continue;
        lump(X, {-.5f, g - f.p.y - .3f, -o - .5f}, {.5f, g - f.p.y + CURB + .35f, -o + .5f}, S(0xa8a49a, M_STONE, .85f, 0, .5f));
        solid(SOL_BOX, q, {.3f, 0, .3f}, yaw, foot, f.p.y + Y + H, f.p.y + Y + H, SF_METAL);
      }
      latticeBeam(X, -f.b, -f.a, Y, H, .8f, G, fine);
      if (fine) {
        const vec3 c = f.p + right * ((f.a + f.b) * .5f);
        solid(SOL_BOX, c, {.5f, 0, (f.b - f.a) * .5f}, yaw, f.p.y + Y - .1f, f.p.y + Y + H, f.p.y + Y + H, SF_METAL);
      }
      const auto hang = [&](const std::vector<RoadBoard> &b, float side, float lo, float hi) {  // side by side in the middle of lo..hi, to the right as they come
        MB m = on(X, {side * .5f, 0, 0}, {side, 0, 0});
        float w = .4f * (b.size() - 1);
        for (auto &q : b) w += boardSize(q).x;
        float x = clampf((lo + hi) * .5f - w * .5f, lo, std::max(lo, hi - w));
        for (auto &q : b) {
          const vec2 s = boardSize(q);
          roadBoard(m, q, x + s.x * .5f, Y + H * .5f - std::min(s.y * .5f, 1.25f), fine);
          x += s.x + .4f;
        }
      };
      if (f.s->kind == 'c')
        hang(f.s->on, 1, f.a, f.b - .6f);
      else
        hang(f.s->on, 1, -f.hw, f.hw);
      if (!f.s->other.empty()) hang(f.s->other, -1, -f.left - f.hw, -f.left + f.hw);
    }
    for (auto &g : roadside().gore) {
      if (!hereIn(t, g.p)) continue;
      const mat4 X = mAt(g.p, atan2f(-g.d.z, -g.d.x));
      lump(X, {-.07f, -.4f, -.07f}, {.07f, 4.3f, .07f}, G);
      MB m = on(X, {.08f, 0, 0}, {1, 0, 0});
      m.st = S(0xf0f0ea, M_PLAIN, .5f, .1f);
      m.bbox({-.85f, 2.2f, 0}, {.85f, 4.4f, .05f});
      m.st = S(gTown.ink("street_sign", 0x0c5c3a), M_PLAIN, .5f, .1f);
      m.bbox({-.8f, 2.25f, .05f}, {.8f, 4.35f, .075f}, 16);
      roadArrow(m, 0, 2.85f, .95f, 'r', 0xf0f0ea);
      if (!fine) continue;
      typeSet(m, tType[0], g.no, 0, 3.85f, .09f, .62f, 0xf0f0ea, .12f);
      solid(SOL_CYL, g.p, {.1f, 0, .1f}, 0, g.p.y - .4f, g.p.y + 4.3f, g.p.y + 4.3f, SF_METAL, true);
    }
  }
  void townMasts(const TownTile &t, bool fine) {
    constexpr float H = 30;
    for (vec3 p : roadside().mast) {
      if (!hereIn(t, p)) continue;
      MB m = mb();
      m.X = mAt(p, 0);
      m.st = S(0xa4aaac, M_METAL, .5f, 0, .4f);
      m.cyl({0, -.5f, 0}, {0, H, 0}, fine ? .34f : .4f, fine ? .14f : .24f, fine ? 10 : 5, false);
      m.cyl({0, H - .55f, 0}, {0, H - .4f, 0}, 1.05f, 1.05f, fine ? 12 : 6);
      m.cyl({0, H, 0}, {0, H + .3f, 0}, .3f, .1f, 6);
      for (int i = 0, n = fine ? 8 : 4; i < n; i++) {
        const float a = TAU * i / n, c = cosf(a), s = sinf(a), k = fine ? .24f : .42f;
        m.st = S(0x5c6264, M_METAL, .5f, 0, .4f);
        m.box({c * 1.3f, H - .5f, s * 1.3f}, {k, .13f, k});
        m.st = streetLampGlass(.5f);
        m.box({c * 1.3f, H - .66f, s * 1.3f}, {k * .8f, .03f, k * .8f}, 8);
      }
      if (!fine) continue;
      m.st = S(0xa8a49a, M_STONE, .85f, 0, .5f);
      m.cyl({0, -.4f, 0}, {0, CURB + .25f, 0}, .62f, .62f, 12);
      solid(SOL_CYL, p, {.42f, 0, .42f}, 0, p.y - .5f, p.y + H, p.y + H, SF_METAL);
      lights.push_back({p + vec3{0, 21, 0}, vec3{2.6f, 1.75f, .95f} * 9.f, 60, {0, -1, 0}, .25f});
    }
  }

  // ---- noise walls. The city has surveyed every fence; those that run unbroken along these four roads, with the back of a yard or a block behind them, are walls. ----
  struct NoiseWalls {
    struct Piece {
      vec2 a, b;
      int kind, seed;
    };
    std::vector<std::vector<Piece>> in;  // by tile
    std::set<std::array<int, 4>> has;    // the fences they stand in for
    static std::array<int, 4> key(vec2 a, vec2 b) { return {(int)lroundf(a.x * 64), (int)lroundf(a.y * 64), (int)lroundf(b.x * 64), (int)lroundf(b.y * 64)}; }
  };
  static bool before(const TownHouse &h, vec2 a, vec2 b, float far_) {  // does that line cross the ground before the front of h, up to far_ from it?
    const size_t n = h.p.size(), m = h.main % n;
    const vec2 A = h.p[m], e = h.p[(m + 1) % n] - A;
    const float w = len(e);
    if (w < .1f) return false;
    const vec2 t = e * (1 / w), o{t.y, -t.x};
    const float s0 = dot(a - A, t), s1 = dot(b - A, t), d0 = dot(a - A, o), d1 = dot(b - A, o);
    float lo = 0, hi = 1;  // the part of it as wide as the front
    if (fabsf(s1 - s0) < 1e-3f) {
      if (s0 < -1 || s0 > w + 1) return false;
    } else {
      const float p = (-1 - s0) / (s1 - s0), q = (w + 1 - s0) / (s1 - s0);
      lo = std::max(lo, std::min(p, q)), hi = std::min(hi, std::max(p, q));
      if (lo >= hi) return false;
    }
    const float u = lerp(d0, d1, lo), v = lerp(d0, d1, hi);
    return std::max(u, v) > 0 && std::min(u, v) < far_;
  }
  static const NoiseWalls &noiseWalls() {
    static const NoiseWalls all = [] {
      NoiseWalls o;
      o.in.resize((size_t)gTown.nx * gTown.nz);
      static const char *const along[] = {"FANSHAWE PARK ROAD", "WONDERLAND ROAD NORTH", "RICHMOND STREET", "VETERANS MEMORIAL PARKWAY"};
      const auto way = [&](const TownRoad &r) {
        for (int k = 0; k < 4; k++)
          if (named(r, along[k])) return k;
        return -1;
      };
      struct Cand {
        vec2 a, b, u;       // u: away from the road
        int road, seg, side, way, tile, set;
        float s, off, len;  // along that road, and from its kerb
        bool link, yard;
      };
      std::vector<Cand> c;
      std::vector<bool> tile(o.in.size());
      for (auto &r : gTown.road)
        if (way(r) >= 0)
          for (size_t i = 1; i < r.p.size(); i++)
            for (float f = 0, l = len(flat(r.p[i] - r.p[i - 1])); f <= l + 20; f += 20)
              if (const vec3 q = lerp(r.p[i - 1], r.p[i], std::min(1.f, f / std::max(l, .1f))); q.z < -1500)
                for (float x : {-46.f, 46.f})
                  for (float z : {-46.f, 46.f}) tile[(size_t)gTown.iz(q.z + z) * gTown.nx + gTown.ix(q.x + x)] = true;
      for (size_t i = 0; i < tile.size(); i++) {
        if (!tile[i]) continue;
        const int tx = (int)i % gTown.nx, tz = (int)i / gTown.nx;
        const TownTile &t = gTown.get(tx, tz);
        std::vector<int> near;
        for (int z = std::max(0, tz - 1); z <= std::min(gTown.nz - 1, tz + 1); z++)
          for (int x = std::max(0, tx - 1); x <= std::min(gTown.nx - 1, tx + 1); x++)
            for (int id : gTown.roadsIn[(size_t)z * gTown.nx + x])
              if (way(gTown.road[id]) >= 0 && std::find(near.begin(), near.end(), id) == near.end()) near.push_back(id);
        for (auto &q : t.fence) {
          const float L = len(q.b - q.a);
          if ((q.kind > 2 && q.kind != 5 && q.kind != 8) || L < .3f) continue;
          const vec2 m = (q.a + q.b) * .5f, d = (q.b - q.a) * (1 / L);
          Cand k{};
          k.off = 38;
          k.road = -1;
          for (int id : near) {
            const TownRoad &r = gTown.road[id];
            float at = 0;
            for (size_t j = 1; j < r.p.size(); j++) {
              const vec2 p{r.p[j - 1].x, r.p[j - 1].z}, e = vec2{r.p[j].x, r.p[j].z} - p;
              const float l = len(e);
              if (l < .1f) continue;
              const vec2 v = e * (1 / l), w = m - p;
              const float s = dot(w, v), n = w.y * v.x - w.x * v.y, off = fabsf(n) - r.hw;
              if (s > -2 && s < l + 2 && off > 2 && off < k.off && (off < 20 || way(r) == 3)) k = {q.a, q.b, vec2{-v.y, v.x} * (n < 0 ? -1.f : 1.f), id, (int)j, n < 0 ? -1 : 1, way(r), (int)i, -1, at + s, off, L, fabsf(dot(d, v)) < .95f, false};
              at += l;
            }
          }
          if (k.road >= 0 && (!k.link || L < 4)) c.push_back(k);
        }
      }
      // of two in a row the one at the road
      std::map<std::pair<int, int>, std::vector<int>> row;
      for (size_t i = 0; i < c.size(); i++)
        if (!c[i].link) row[{c[i].road, c[i].side}].push_back((int)i);
      std::vector<bool> out(c.size());
      for (auto &g : row)
        for (int i : g.second)
          for (int j : g.second)
            if (c[j].off < c[i].off - 1 && fabsf(c[j].s - c[i].s) < c[j].len * .5f) out[i] = true;
      for (size_t i = 0; i < c.size(); i++) {  // a door that looks at it: such walls stand behind yards, so there it stays the fence it is
        const int tx = c[i].tile % gTown.nx, tz = c[i].tile / gTown.nx;
        for (int z = std::max(0, tz - 1); z <= std::min(gTown.nz - 1, tz + 1) && !out[i]; z++)
          for (int x = std::max(0, tx - 1); x <= std::min(gTown.nx - 1, tx + 1) && !out[i]; x++)
            for (auto &h : gTown.get(x, z).house)
              if (h.y0 <= 0 && (h.kind == TB_HOUSE || h.kind == TB_ROW || h.kind == TB_FLATS) && before(h, c[i].a, c[i].b, 25)) {
                out[i] = true;
                break;
              }
      }
      // joined into runs
      std::map<std::pair<int, int>, std::vector<int>> ends;
      const auto cell = [](vec2 q) { return std::pair<int, int>{(int)floorf(q.x / 3), (int)floorf(q.y / 3)}; };
      for (size_t i = 0; i < c.size(); i++)
        if (!out[i]) ends[cell(c[i].a)].push_back((int)i), ends[cell(c[i].b)].push_back((int)i);
      const auto touching = [&](int i, float gap, auto &&fn) {
        for (vec2 q : {c[i].a, c[i].b})
          for (int x = -1; x <= 1; x++)
            for (int z = -1; z <= 1; z++) {
              const auto g = ends.find({cell(q).first + x, cell(q).second + z});
              if (g == ends.end()) continue;
              for (int j : g->second)
                if (j != i && std::min(len(c[j].a - q), len(c[j].b - q)) < gap) fn(j, len(c[j].a - q) < gap ? c[j].a : c[j].b, q);
            }
      };
      for (size_t i = 0; i < c.size(); i++) {  // a short piece across belongs to a wall only between two others
        if (!c[i].link) continue;
        bool a = false, b = false;
        touching((int)i, .5f, [&](int j, vec2, vec2 q) {
          if (!c[j].link) (len(q - c[i].a) < .01f ? a : b) = true;
        });
        if (!a || !b) out[i] = true;
      }
      int sets = 0;
      for (size_t i = 0; i < c.size(); i++) {
        if (out[i] || c[i].set >= 0) continue;
        std::vector<int> run{(int)i};
        c[i].set = sets;
        for (size_t k = 0; k < run.size(); k++)
          touching(run[k], 2.2f, [&](int j, vec2, vec2) {
            if (!out[j] && c[j].set < 0) c[j].set = sets, run.push_back(j);
          });
        sets++;
        float L = 0, yard = 0;
        for (int j : run) {
          Cand &q = c[j];
          L += q.len;
          const vec2 m = (q.a + q.b) * .5f, v{-q.u.y, q.u.x};
          bool home = false, before = false;
          const int tx = q.tile % gTown.nx, tz = q.tile / gTown.nx;
          for (int z = std::max(0, tz - 1); z <= std::min(gTown.nz - 1, tz + 1); z++)
            for (int x = std::max(0, tx - 1); x <= std::min(gTown.nx - 1, tx + 1); x++)
              for (auto &h : gTown.get(x, z).house) {
                if (h.y0 > 0 || fabsf(h.p[0].x - m.x) > 90 || fabsf(h.p[0].y - m.y) > 90) continue;
                float f0 = 1e9f, f1 = -1e9f, s0 = 1e9f, s1 = -1e9f;
                for (vec2 p : h.p) f0 = std::min(f0, dot(p - m, q.u)), f1 = std::max(f1, dot(p - m, q.u)), s0 = std::min(s0, dot(p - m, v)), s1 = std::max(s1, dot(p - m, v));
                before |= s0 < 1 && s1 > -1 && f0 < 0 && f1 > -q.off;
                home |= s0 < 9 && s1 > -9 && f0 > 0 && f0 < 45 && (h.kind == TB_HOUSE || h.kind == TB_ROW || h.kind == TB_FLATS);
              }
          if (before) L = -1e9f;
          if (home) yard += q.len;
        }
        if (L < 40 || yard < L * .5f) continue;
        Rng r((int)(c[i].a.x * 3) * 31 + (int)(c[i].a.y * 3));
        static const int kinds[4][4] = {{0, 0, 1, 0}, {2, 2, 1, 2}, {1, 3, 0, 1}, {2, 2, 2, 2}};  // Fanshawe Park brick, Wonderland and the parkway grey boards of concrete, Richmond tan
        const int kind = kinds[c[i].way][r.i(4)];
        for (int j : run) {
          o.in[c[j].tile].push_back({c[j].a, c[j].b, kind, (int)i});
          o.has.insert(NoiseWalls::key(c[j].a, c[j].b));
        }
      }
      return o;
    }();
    return all;
  }
  static bool walled(const TownTile::Fence &q) { return !noiseWalls().has.empty() && noiseWalls().has.count(NoiseWalls::key(q.a, q.b)); }
  void townNoise(const TownTile &t, bool fine) {
    const int tile = gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1);
    static const unsigned trim[] = {0xb8ab98, 0xc4b8a0, 0x989c94, 0x74594a};
    static const float high[] = {2.25f, 2.2f, 2.6f, 2.35f};
    for (auto &q : noiseWalls().in[tile]) {
      const vec2 d = q.b - q.a;
      const float L = len(d), yaw = atan2f(d.y, d.x), H = high[q.kind];
      const int n = std::max(1, (int)roundf(L / 3.8f));
      const Mat mat = q.kind == 0 || q.kind == 3 ? M_BRICK : M_STONE;
      for (int i = 0; i < n; i++) {
        const vec2 a = q.a + d * ((float)i / n), b = q.a + d * ((i + 1.f) / n), c = (a + b) * .5f, w = vec2{-d.y, d.x} * (.45f / std::max(L, .01f));
        bool way = false;  // never over a path, a driveway or a pavement
        for (vec2 g : {a + (b - a) * .1f, c, a + (b - a) * .9f})
          for (float s : {-1.f, 1.f}) {
            const TownClass k = gTown.at(g.x + w.x * s, g.y + w.y * s);
            way |= Town::low(k) || k == TC_WALK || k == TC_PATH || k == TC_WATER || !clearOfRoads(g, .5f);
          }
        if (way) continue;
        const float ya = gTown.lift(a.x, a.y), yb = gTown.lift(b.x, b.y), base = std::min(ya, yb), foot = -.4f, top = (ya + yb) * .5f - base + CURB + H, hl = L * .5f / n;
        const mat4 X = mAt({c.x, base, c.y}, yaw);
        const Mark from = mark();
        {  // bricks counted on along the whole wall: from afar the corners of two pieces become one point, and their texture has to agree there
          const float turn = roundf(yaw / (PI / 8)) * (PI / 8), sg = cosf(turn) < -.01f || sinf(turn) < -.99f ? -1.f : 1.f;
          const vec2 k = vec2{cosf(turn), sinf(turn)} * sg, o{t.x0, t.z0};
          const float u0 = dot(a - o, k), u1 = dot(b - o, k), v = base - gTown.lift(t.x0, t.z0);
          MB m = mb();
          m.X = X;
          m.st = S(ledgeColour(5 + q.kind), mat, .92f, 0, .6f);
          m.quadUV({-hl, foot, .1f}, {hl, foot, .1f}, {hl, top, .1f}, {-hl, top, .1f}, {u0, v + foot, u1, v + top});
          m.quadUV({hl, foot, -.1f}, {-hl, foot, -.1f}, {-hl, top, -.1f}, {hl, top, -.1f}, {u1, v + foot, u0, v + top});
          if (!fine) m.quad({-hl, top, .1f}, {hl, top, .1f}, {hl, top, -.1f}, {-hl, top, -.1f});
        }
        if (!fine) continue;
        lump(X, {-hl, top, -.16f}, {hl, top + .09f, .16f}, S(trim[q.kind], M_STONE, .85f, 0, .4f), 0);
        if (hl > .5f) lump(X, {-hl - .2f, foot, -.2f}, {-hl + .2f, top + .2f, .2f}, S(rgb(q.kind == 0 ? ledgeColour(5) : trim[q.kind]) * .94f, mat, .9f, 0, .6f));
        if (q.kind == 2) {  // boards of concrete between posts
          MB m = mb();
          m.X = X;
          m.st = S(0x5c6058, M_PLAIN, .95f);
          for (float y = top - .5f; y > foot + .6f; y -= .5f)
            for (float s : {-1.f, 1.f}) m.bbox({-hl, y - .025f, s > 0 ? .1f : -.115f}, {hl, y + .025f, s > 0 ? .115f : -.1f}, s > 0 ? 16 | 3 : 32 | 3);
        }
        solid(SOL_BOX, {c.x, 0, c.y}, {hl + .02f, 0, .12f}, yaw, base + foot, base + top + .09f, base + top + .09f, mat == M_BRICK ? SF_BRICK : SF_CONCRETE);
        Ledge g{};  // each panel falls by itself
        g.h = H + .09f, g.look = 5 + q.kind, g.sol = (int)from.s, g.nsol = 1, g.v0 = (uint32_t)walls.v.size();
        g.a = {a.x, base + top - H, a.y}, g.b = {b.x, base + top - H, b.y};
        for (size_t k = from.i; k < mesh.i.size(); k++) walls.i.push_back(mesh.i[k] - (uint32_t)from.v + g.v0);
        walls.v.insert(walls.v.end(), mesh.v.begin() + from.v, mesh.v.end());
        mesh.v.resize(from.v), mesh.i.resize(from.i);
        g.nv = (uint32_t)walls.v.size() - g.v0;
        const size_t had = props.size();
        prop(PR_LEDGE, {c.x, CURB, c.y}, yaw);
        if (props.size() > had) props.back().ledge = (int)ledges.size(), props.back().size = {1, g.h};
        ledges.push_back(g);
      }
    }
  }

  // ---- Wellington Road is dug up from 2026 to 2028. Drums stand where no lane runs: along the free strip at the kerb, else behind the kerb ----
  static void drum(MB &m) {
    static const unsigned col[] = {0xf0641a, 0xf0641a, 0xecebe4, 0xf0641a, 0xecebe4, 0xf0641a};
    static const float y[] = {.08f, .34f, .48f, .62f, .76f, 1.0f};
    m.st = S(0x1c1c1e, M_RUBBER, .9f);
    m.cyl({0, 0, 0}, {0, .08f, 0}, .34f, .33f, 12);
    for (int i = 1; i < 6; i++) {
      m.st = S(col[i], M_PLAIN, .55f, i == 2 || i == 4 ? .08f : .03f);
      m.cyl({0, y[i - 1], 0}, {0, y[i], 0}, .29f - i * .008f, .282f - i * .008f, 12, i == 5);
    }
  }
  static bool dugUp(const TownRoad &r) { return r.rank == 2 && !r.high() && named(r, "WELLINGTON ROAD") && r.p[0].z > 1700 && r.p[0].z < 3700 && fabsf(r.p[0].x - 1500) < 350; }
  void townWorks(const TownTile &t, const std::vector<int> &ids) {
    constexpr float Z0 = 1700, Z1 = 3330;  // from the river's hill to south of Commissioners
    static const vec2 news[] = {{1401, 1832}, {1686, 3297}};  // for those who come from the north, and from the south
    const Mark from = mark();
    for (int id : ids) {
      const TownRoad &r = gTown.road[id];
      if (!dugUp(r)) continue;
      const float a = gMap.node[r.n0].rx + 12, b = gMap.node[r.n1].rx + 12;
      for (float s : {1.f, -1.f}) {
        const int lanes = s > 0 ? r.fwd : r.back;
        if (!lanes) continue;
        townAlong(t, r.p, a, b, 4.5f, [&](const TownRun &q, float st, int k) {
          if (q.p.z < Z0 || q.p.z > Z1) return;
          const vec3 n{-q.d.z * s, 0, q.d.x * s}, d = q.d * s;
          const auto at = [&](float u, float v) { return q.p + d * u + n * v; };
          const auto low = [&](float u, float v) {
            const vec3 g = at(u, v);
            return Town::low(gTown.at(g.x, g.z));
          };
          float kerb = r.hw - .8f;  // as surveyed, which the road is only near
          while (kerb < r.hw + 2.6f && low(0, kerb)) kerb += .2f;
          for (float u : {-2.4f, 0.f, 2.4f})  // a driveway or a side street
            if (low(u, kerb + .7f)) return;
          const float edge = r.bike[s < 0].kind ? r.hw : r.line ? r.line->at(r.line->cut[s < 0].back(), q.s) * s : r.lane(lanes - 1, lanes) + r.laneW(lanes) * .5f, room = kerb - edge;
          const bool strip = room > 1.5f;
          const float o = strip ? edge + .7f : std::max(kerb + .45f, edge + .5f);
          for (auto &w : townStops())
            if (len(flat(w.p - q.p)) < r.hw + 14) return;
          prop(PR_DRUM, at(0, o) + vec3{0, strip ? 0 : CURB, 0}, k * 1.7f);
          if (strip) {  // the asphalt is off
            MB m = mb();
            m.st = S(k % 3 ? 0x6e563c : 0x7c654a, M_ROCK, .95f);
            const vec3 A = at(-st * .5f, kerb - .05f), B = at(st * .5f, kerb - .05f), C = at(st * .5f, o + .45f), D = at(-st * .5f, o + .45f), up{0, .02f, 0};
            m.quad(D + up, C + up, B + up, A + up);
          }
          const vec3 v = at(0, kerb + 1.1f);
          const mat4 X = mAt({v.x, CURB, v.z}, atan2f(-d.z, -d.x));  // +x: to those who arrive
          if (const vec2 w = news[s < 0]; !newsUp && len(vec2{v.x - w.x, v.z - w.y}) < st) newsUp = true, worksBoard(X);
          if (k % 26 == 9) worksSign(X);
        });
      }
    }
    drape(from);
    for (size_t k = from.s; k < sol.size(); k++) {
      const float y = gTown.lift(sol[k].cx, sol[k].cz);
      sol[k].y0 += y, sol[k].ya += y, sol[k].yb += y;
    }
    newsUp = false;
  }
  bool newsUp = false;
  void worksSign(const mat4 &X) {  // an orange diamond on a post
    lump(X, {-.04f, -.3f, -.04f}, {.04f, 2.5f, .04f}, S(0x8c9094, M_METAL, .5f, 0, .4f));
    solid(SOL_CYL, xform(X, {0, 0, 0}), {.06f, 0, .06f}, 0, CURB, CURB + 2.9f, CURB + 2.9f, SF_METAL, true);
    MB m = on(X, {.05f, 2.3f, 0}, {1, 0, 0});
    for (int k = 0; k < 2; k++) {
      const float s = k ? .60f : .66f, z = .012f * k;
      m.st = S(k ? 0xf07818 : 0x18181a, M_PLAIN, .5f, k ? .06f : 0);
      m.quad({-s, 0, z}, {0, -s, z}, {s, 0, z}, {0, s, z});
      if (!k) m.st = S(0x9aa0a2, M_METAL, .5f), m.quad({s, 0, -.01f}, {0, -s, -.01f}, {-s, 0, -.01f}, {0, s, -.01f});
    }
    typeSet(m, tType[0], "ROAD", 0, .13f, .03f, .24f, 0x18181a, .02f);
    typeSet(m, tType[0], "WORK", 0, -.13f, .03f, .24f, 0x18181a, .02f);
  }
  void worksBoard(const mat4 &X) {
    for (float z : {-1.1f, 1.1f}) lump(X, {-.06f, -.3f, z - .06f}, {.06f, 1.2f, z + .06f}, S(0x9a7a50, M_WOOD, .9f));
    MB m = on(X, {.06f, 1.1f, 0}, {1, 0, 0});
    m.st = S(0xf07818, M_PLAIN, .55f, .05f);
    m.bbox({-1.5f, 0, -.03f}, {1.5f, 1.7f, 0});
    solid(SOL_BOX, xform(X, {0, 0, 0}), {.1f, 0, 1.5f}, atan2f(X.m[2], X.m[0]), CURB, CURB + 2.8f, CURB + 2.8f, SF_WOOD, true);
    typeSet(m, tType[0], "WELLINGTON ROAD", 0, 1.36f, .012f, .26f, 0x18181a, .02f);
    typeSet(m, tType[0], "WORK 2026 TO 2028", 0, .9f, .012f, .24f, 0x18181a, .02f);
    typeSet(m, tType[0], "EXPECT DELAYS", 0, .42f, .012f, .26f, 0x18181a, .02f);
  }
  // ---- the arm with lights over Dundas before the tracks at Hale: it stands on the north side, for those who drive into town ----
  struct SignalBridge {
    bool there = false;
    mat4 X;      // its foot; +x: to those who arrive, +z: over the road
    float A = 0; // how far it reaches
    static constexpr float Y = 5.9f;
    template <class F>
    void lamps(F &&fn) const {  // fn(middle, which way it looks, left or right of a pair)
      for (float s : {1.f, -1.f})
        for (float c : {A - .7f, A * .55f, A * .2f})
          for (float e : {-.4f, .4f}) fn(vec3{s * .42f, Y + .42f, c + e}, s, e > 0);
    }
  };
  static const SignalBridge &signalBridge() {
    static const SignalBridge all = [] {
      SignalBridge o;
      for (auto &q : gTown.thing) {
        if (fabsf(q.p.x - 4141) > 12 || fabsf(q.p.y + 1628) > 12 || !gTown.looks[q.look].is("type", "railcross")) continue;
        const mat4 T = mAt({q.p.x, 0, q.p.y}, q.yaw + (cosf(q.yaw) < 0 ? PI : 0));  // +x: east
        float z = -(q.hw + 1.4f);
        vec3 p{};
        for (int i = 0; i < 16 && !o.there; i++, z -= .5f) {
          p = xform(T, {30.2f, 0, z});
          if (!Town::low(gTown.at(p.x, p.z)) && clearOfRoads({p.x, p.z}, .7f)) o.there = true, o.A = -z - .9f;  // to the middle of the road
        }
        p.y = gTown.lift(p);
        o.X = mAt(p, atan2f(T.m[2], T.m[0]));
        break;
      }
      return o;
    }();
    return all;
  }
  static void bridgeLit(MB &b, vec3 cross, float t) {  // while a train keeps that crossing shut, see trains.h
    const SignalBridge &q = signalBridge();
    if (!q.there || len(flat(cross) - vec3{4141, 0, -1628}) > 15) return;
    b.X = q.X;
    b.st = S(0xff2018, M_GLOW, .3f, 1);
    q.lamps([&](vec3 c, float s, bool right) {
      if ((fmodf(t, 1.f) < .5f) == right) b.cyl({c.x + s * .1f, c.y, c.z}, {c.x + s * .13f, c.y, c.z}, .19f, .19f, 10);
    });
  }
  void townSignalBridge(const TownTile &t, bool fine) {
    const SignalBridge &q = signalBridge();
    const vec3 p = xform(q.X, {0, 0, 0});
    if (!q.there || !hereIn(t, p)) return;
    const mat4 &X = q.X;
    const float A = q.A, Y = q.Y;
    const Finish G = S(0xa4a8a8, M_METAL, .55f, 0, .4f), K = S(0x1a1a1c, M_PLAIN, .7f);
    for (float x : {-.4f, .4f}) lump(X, {x - .11f, -.4f, -.11f}, {x + .11f, Y + 1.1f, .11f}, G);
    latticeBeam(X, -.1f, A, Y, .9f, .8f, G, fine);
    if (fine) {
      lump(X, {-.7f, -.3f, -.45f}, {.7f, CURB + .3f, .45f}, S(0xa8a49a, M_STONE, .85f, 0, .5f));
      for (float y = 1; y < Y; y += .9f) lump(X, {-.3f, y, -.04f}, {.3f, y + .06f, .04f}, G, 0);
      const float yaw = atan2f(X.m[2], X.m[0]);
      solid(SOL_BOX, p, {.55f, 0, .2f}, yaw, p.y - .4f, p.y + Y + 1.1f, p.y + Y + 1.1f, SF_METAL);
      solid(SOL_BOX, xform(X, {0, 0, A * .5f}), {.45f, 0, A * .5f}, yaw, p.y + Y, p.y + Y + .95f, p.y + Y + .95f, SF_METAL);
    }
    MB m = mb();
    m.X = X;
    q.lamps([&](vec3 c, float s, bool) {
      m.st = K;
      m.cyl(c, {c.x + s * .05f, c.y, c.z}, .34f, .34f, fine ? 14 : 6);
      m.st = S(0x4c1216, M_PLAIN, .3f);
      m.cyl({c.x + s * .05f, c.y, c.z}, {c.x + s * .1f, c.y, c.z}, .16f, .16f, fine ? 12 : 5);
      m.st = K;
      if (fine) m.box({c.x + s * .18f, c.y + .19f, c.z}, {.14f, .015f, .17f});
    });
  }

  // ---- the walls of big boxes that nobody described and that have no shop on them: brick or tan with piers and a band, ribbed metal over a brick base, or cast slabs ----
  static void ribs(MB &m, float x0, float x1, float y0, float y1, float z = 0) {  // upright, .3 m apart: the picture of corrugated sheet lies on its side
    const vec3 n{0, 0, 1};
    const uint32_t i = m.vert({x0, y0, z}, n, {y0, x0 * .3f});
    m.vert({x1, y0, z}, n, {y0, x1 * .3f}), m.vert({x1, y1, z}, n, {y1, x1 * .3f}), m.vert({x0, y1, z}, n, {y1, x0 * .3f});
    m.tri(i, i + 1, i + 2), m.tri(i, i + 2, i + 3);
  }
  static int boxKind(const TownHouse &h) {  // 0 brick, 1 metal, 2 slabs
    const int q = h.seed / 3 % 10;
    return h.kind == TB_STORE ? q < 6 ? 0 : q < 8 ? 1 : 2 : q < 2 ? 0 : q < 8 ? 1 : 2;
  }
  static unsigned boxEdge(const TownHouse &h) {  // the sheet metal along the roof: mostly dark
    static const unsigned c[] = {0x34383a, 0x3c342e, 0x2c3e4c, 0x34383a, 0xd8d8d2, 0x5a2a24};
    return c[h.seed / 5 % 6];
  }
  void boxWall(MB &m, const TownHouse &h, const Lot &l, float w, float H, bool front, bool yard) {  // yard: trucks get to it
    const int k = boxKind(h);
    const unsigned s = h.seed;
    static const unsigned sheet[] = {0xd4d4ce, 0xc0c4c6, 0xb8ae98, 0x98a2a8, 0xdcd8cc, 0xa8a498}, brick[] = {0xb49a7a, 0x9a7058, 0x8c5644, 0xa8a49a, 0xc0a684}, slab[] = {0xc8c2b4, 0xb4aea2, 0xd0c8b8, 0xa8a8a2}, accent[] = {0x7c4a3a, 0x3c5c7c, 0x4a5a64, 0x3a5a48, 0x5c5048, 0x9a8a70};
    const Finish low = S(brick[s / 11 % 5], s / 11 % 5 == 3 ? M_STONE : M_BRICK, .9f, 0, .5f);
    const float base = H < 4.2f ? .9f : (s & 1) ? 1.1f : 2.4f;
    if (k == 1) {
      m.st = S(sheet[s / 7 % 6], M_CORRUGATE, .6f, 0, .5f);
      ribs(m, 0, w, base, H);
      m.st = low;
      flatWall(m, 0, w, 0, base);
      if (w > 2) m.bbox({0, 0, 0}, {w, base, .09f}, 16);
    } else {
      m.st = k ? S(slab[s / 7 % 4], M_STONE, .9f, 0, .3f) : wallOf(l);
      flatWall(m, 0, w, 0, H);
      if (w > 2) {
        m.st = k ? S(rgb(slab[s / 7 % 4]) * .72f, M_STONE, .9f, 0, .3f) : wallOf(l, .70f);
        m.bbox({0, 0, 0}, {w, k ? .6f : 1, .08f}, 16);
      }
    }
    if (w < 7 || H < 3.4f) return;
    if (k != 1 || s % 3 == 0) {  // a coloured band below the roof
      m.st = S(accent[s / 13 % 6], k == 1 ? M_METAL : M_STONE, .7f, 0, .3f);
      m.bbox({0, H - 1.25f, 0}, {w, H - .65f, .14f}, 16);
    }
    if (k != 1) {  // piers, or the joints between the slabs
      const int n = std::max(2, (int)roundf(w / (k ? 6.f : 8.5f)));
      if (!k) m.st = wallOf(l, .88f);
      for (int i = k ? 1 : 0; i <= n - (k ? 1 : 0); i++) {
        const float x = clampf(i * w / n, .35f, w - .35f);
        if (!k)
          m.bbox({x - .35f, 0, 0}, {x + .35f, H - .45f, .2f}, 16);
        else if (!farView)
          m.st = S(rgb(slab[s / 7 % 4]) * .45f, M_STONE, .95f), m.quad({x - .02f, .6f, .02f}, {x + .02f, .6f, .02f}, {x + .02f, H, .02f}, {x - .02f, H, .02f});
      }
    }
    const float r = e_(h.seed, (int)(w * 7));
    if (yard && (r < .55f || !front)) {  // doors for lorries, in a group, and a small one for people
      const int n = clampf(floorf(w * .5f / 4.4f), 1, 5);
      const float x0 = 1.6f + (w - n * 4.4f - 4) * e_(h.seed + 3, n), top = std::min(H - .9f, 3.5f);
      if (x0 > 0 && top > 2.6f)
        for (int i = 0; i < n; i++) {
          const float x = x0 + i * 4.4f + 1.7f;
          m.st = S(0x2a2c2e, M_RUBBER, .9f);  // the frame a truck backs into
          m.bbox({x - 1.62f, .3f, 0}, {x + 1.62f, top + .22f, .26f}, 16);
          m.st = S((s >> 2) & 3 ? 0xd8d8d0 : 0x8a9298, M_CORRUGATE, .6f, 0, .5f);
          m.bbox({x - 1.32f, .3f, 0}, {x + 1.32f, top, .42f}, 16);
          if (!farView) m.st = S(0xc89a20, M_PLAIN, .7f), m.bbox({x - 1.62f, .5f, .26f}, {x - 1.38f, 1.f, .4f}, 16), m.bbox({x + 1.38f, .5f, .26f}, {x + 1.62f, 1.f, .4f}, 16);
        }
      if (const float x = x0 + n * 4.4f + .6f; !farView && x > 1 && x < w - 1.2f) {
        m.st = S(accent[s / 13 % 6], M_METAL, .6f, 0, .2f);
        m.bbox({x - .48f, 0, 0}, {x + .48f, 2.15f, .16f}, 20);
      }
    } else if (front && w > 12 && H > 3.8f) {  // the office at one end: a strip of windows
      const float len_ = std::min(w * .45f, 18.f), a = (s & 2) ? w - len_ - 1.2f : 1.2f, y0 = 1.15f, y1 = 2.55f;
      m.st = S(0x24323a, M_PLAIN, .10f);
      m.quad({a, y0, .215f}, {a + len_, y0, .215f}, {a + len_, y1, .215f}, {a, y1, .215f});
      m.st = S(0x3a3e40, M_METAL, .5f, 0, .3f);
      m.bbox({a - .1f, y1, 0}, {a + len_ + .1f, y1 + .14f, .34f}, 16), m.bbox({a - .1f, y0 - .12f, 0}, {a + len_ + .1f, y0, .28f}, 16);
      if (!farView)
        for (int i = 0, n = std::max(1, (int)(len_ / 1.5f)); i <= n; i++) m.bbox({a + len_ * i / n - .035f, y0, 0}, {a + len_ * i / n + .035f, y1, .27f}, 28);
    }
  }

  // ---- synagogues, mosques, temples and kingdom halls are mapped as places of worship like the churches, and look nothing like them ----
  static bool otherFaith(const TownHouse &h) {
    if (h.kind != TB_CHURCH || !h.name || gTown.looks[h.look].has("type") || gTown.looks[h.look].has("facade")) return false;
    const std::string s = gTown.text(h.name);
    for (const char *k : {"SYNAGOGUE", "CONGREGATION BETH", "CONGREGATION OR ", "TEMPLE ISRAEL", "MOSQUE", "ISLAMIC", "SIKH", "HINDU", "BUDDHIST", "QUANG TEMPLE", "KINGDOM HALL"})
      if (s.find(k) != std::string::npos) return true;
    return false;
  }
  void townPrayerHall(const TownHouse &o, bool fine) {  // low, brick, flat roof, tall narrow windows, a glazed way in
    static const std::vector<TownLook> looks = lookList({
        "facade=blank|mat=brick|wall=b49c7c|parapet=.6|G=0|trim=d0c8b4|cornice=.15",
        "facade=blank|mat=brick|wall=8c5a46|parapet=.6|G=0|trim=c8bea8|cornice=.15",
        "facade=blank|mat=brick|wall=c4b496|parapet=.6|G=0|trim=e0d8c4|cornice=.15",
    });
    TownHouse h = o;
    h.H = std::min(h.H, 6.2f);
    h.floors = 1;
    TownLook k = looks[h.name % looks.size()];
    for (auto &q : gTown.looks[h.look].kv) {  // what somebody has mapped of it goes first
      const auto e = std::find_if(k.kv.begin(), k.kv.end(), [&](auto &v) { return v.first == q.first; });
      e == k.kv.end() ? k.kv.push_back(q) : void(e->second = q.second);
    }
    townVolume(h, k, fine);
    const Finish T = S(k.ink("trim", 0xd0c8b4), M_STONE, .85f, 0, .5f);
    townWalls(h, [&](MB &m, float w, int e, vec3, vec3) {
      const bool front = e == h.main && w > 5;
      const float c = w * .5f;
      const int n = (int)((w - 1.5f) / 2.6f);
      for (int i = 0; i < n; i++) {
        const float x = (i + .5f) * w / n;
        if (front && fabsf(x - c) < std::min(w - 1, 9.f) * .5f + .6f) continue;  // the doors, and the name over them
        m.st = S(0xffffff, M_WINDOW, .1f);
        const float u = (h.seed % 97 + i) * 3.1f + .9f;
        m.quadUV({x - .4f, 1.3f, .07f}, {x + .4f, 1.3f, .07f}, {x + .4f, 4.7f, .07f}, {x - .4f, 4.7f, .07f}, {u, .4f, u + .8f, 2.6f});
        m.st = T;
        if (fine) m.bbox({x - .5f, 1.15f, 0}, {x + .5f, 1.3f, .16f}, 16);
        if (fine)
          for (float s : {-.5f, .4f}) m.bbox({x + s, 1.3f, 0}, {x + s + .1f, 4.8f, .12f}, 16);
      }
      if (!front) return;
      m.st = S(0xffffff, M_WINDOW, .1f);
      m.quadUV({c - 1.7f, 0, .08f}, {c + 1.7f, 0, .08f}, {c + 1.7f, 2.9f, .08f}, {c - 1.7f, 2.9f, .08f}, {h.seed * 3.1f, 0, h.seed * 3.1f + 3.4f, 2.9f});
      m.st = T;
      m.bbox({c - 2.3f, 2.95f, 0}, {c + 2.3f, 3.3f, 1.7f}, 16);
      for (float s : {-1.f, 1.f}) m.bbox({c + s * 2.0f - .2f, 0, 0}, {c + s * 2.0f + .2f, 2.95f, .3f}, 16);
      if (fine) shopName(m, gTown.text(h.name), 3, c, 4.2f, .08f, std::min(w - 1, 9.f), .6f, 0x3a322a, .02f);
    });
  }

  void townRoadside(const TownTile &t, bool fine) {
    townFrames(t, fine);
    townMasts(t, fine);
    townNoise(t, fine);
    townSignalBridge(t, fine);
  }
