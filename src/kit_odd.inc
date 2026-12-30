// Part of struct Kit, included by world_kit.h.
  // ---- odd things that only Londoners know: the tree trunk carvings of Hamilton Road, the aluminium rhino, Slippery the sea lion, metal trees, the
  //      bicycle on a bus shelter, the beaver fence of the cathedral. What they say is in carvings.h ----
  enum OddKind { OD_SQUIRREL, OD_BEAVER, OD_SASQUATCH, OD_HONEY, OD_BEAR, OD_BAND, OD_EAGLE, OD_PANDAS, OD_MOOSE, OD_RHINO, OD_SEALION, OD_WHITEOAK, OD_GROVE, OD_RED, OD_GREEN, OD_YELLOW, OD_BIKEROOF };
  struct Odd {
    int kind;
    float x, z, face;  // face: compass bearing of its front
    float a, b;        // half its footprint, front to back and across
    float clear;       // no fence or tree of the map within this
    const char *name, *line;
    float yaw() const { return (face - 90) * PI / 180; }
  };
  // Seated on lawns and pavement by the map: the points of the tour lie up to 15 m off, some of them in a road or a fence.
  static const std::vector<Odd> &odds() {
    static const std::vector<Odd> all = {
        {OD_SQUIRREL, 2204, 298.8f, 12, .85f, .6f, 5, "The Thinking Squirrel", "I am thinking. Mostly about nuts. Some about taxes."},
        {OD_BEAVER, 2576, 355.5f, 80, 1, .5f, 0, "Bucky the Beaver", "Measure twice, chew once."},
        {OD_SASQUATCH, 2801, 343, 184, .6f, .7f, 0, "Sasquatch", "Requests? I only know the one song. It is loud."},
        {OD_HONEY, 2830.2f, 346, 184, .5f, .5f, 0, "The Honey Tree", "Shh. Library."},
        {OD_BEAR, 3326.4f, 412.5f, 192, .7f, .6f, 0, "Hamilton C. Price", "After you. I insist."},
        {OD_BAND, 3719.4f, 477, 249, .8f, 2.6f, 0, "The Band", "We take requests. We do not take them well."},
        {OD_EAGLE, 1090, 43.5f, 70, .7f, .5f, 0, "The eagle", "No helmet, but I have feathers."},
        {OD_PANDAS, 172.6f, 500, 70, .6f, .7f, 0, "The pandas", "One is from the bamboo side of the family."},
        {OD_MOOSE, 2415.5f, 174.8f, 160, .45f, .45f, 0, "Moosehead", "The rest of me is on break."},
        {OD_RHINO, -396, 109.3f, 80, 1.9f, .65f, 0, "The rhino", "This is horn number seven. Easy, please."},
        {OD_SEALION, -5452, 2871, 40, 1, .6f, 0, "Slippery", "Sandusky was nice. The fish were better."},
        {OD_WHITEOAK, 273, -474, 250, .25f, .25f, 3, nullptr, nullptr},
        {OD_GROVE, 470, 66.5f, 250, 0, 0, 9.5f, nullptr, nullptr},
        {OD_RED, 514.8f, -196.9f, 160, .1f, .1f, 0, nullptr, nullptr},
        {OD_GREEN, 522.2f, -200, 160, .1f, .1f, 0, nullptr, nullptr},
        {OD_YELLOW, 530.4f, -203, 160, .1f, .1f, 0, nullptr, nullptr},
        {OD_BIKEROOF, 416.8f, -184.9f, 160, .9f, 2.2f, 0, nullptr, nullptr},
    };
    return all;
  }
  static const std::vector<vec4> &beaverFence() {  // round the cathedral lawn, open where paths go in
    static const std::vector<vec4> run = {{-59.5f, -255.5f, -52.6f, -222.2f}, {-48.6f, -215, -41.4f, -180}, {-36, -178, -2, -189.5f}, {7, -191.5f, 24, -197.5f}};
    return run;
  }
  static bool oddClear(vec2 p) {  // no fence or tree of the map here: one of these stands there instead
    if (gTown.file != "london-on") return false;
    if (pitClear(p)) return true;
    // Paved approach at Holy Trinity and the sign outside the Wortley patio.
    if (len(p - vec2{3017.83f, 1698.08f}) < 1.1f || len(p - vec2{-205.22f, 1360.91f}) < 1.f) return true;
    // The two trees planted in the steps and porch at 190 Central.
    if (len(p - vec2{-204.97f,-745.33f}) < .8f || len(p - vec2{-202.11f,-744.56f}) < .8f) return true;
    // The bottom of the veranda stairs at Banting House.
    if (len(p - vec2{1445.55f, -706.f}) < 1.47f) return true;
    for (auto &q : odds())
      if (q.clear > 0 && len(p - vec2{q.x, q.z}) < q.clear) return true;
    if (fabsf(p.x + 56) < 6 && fabsf(p.y + 239) < 20) {
      const vec4 r = beaverFence()[0];
      const vec2 a{r.x, r.y}, d = norm(vec2{r.z, r.w} - a), w = p - a;
      return fabsf(w.x * d.y - w.y * d.x) < 1.5f;
    }
    return false;
  }
  // Lumps that flow into each other, skinned with one mesh: what a chainsaw leaves of a trunk. x forward, y up, z right.
  struct Clay {
    struct Lump {
      bool bone;
      vec3 a, b, r;  // ball: middle, half sizes. bone: from, to, the two radii
      quat q;
      float k;
      vec3 col;
    };
    std::vector<Lump> l;
    vec3 ink = rgb(0x6e482c);
    float k = .06f;     // how softly the next one joins
    float grain = .26f, tone = .62f;  // tone: oiled trunks are darker and browner than their inks look in the sun
    Clay &ball(vec3 c, vec3 r, vec3 fwd = {1, 0, 0}) {  // fwd: where its x points
      l.push_back({false, c, {}, r, qconj(qbasis(fwd, fabsf(fwd.y) > .95f * len(fwd) ? vec3{-1, 0, 0} : vec3{0, 1, 0})), k, ink});
      return *this;
    }
    Clay &bone(vec3 a, vec3 b, float r0, float r1) {
      l.push_back({true, a, b, {r0, r1, 0}, {}, k, ink});
      return *this;
    }
    Clay &limb(const std::vector<vec3> &p, const std::vector<float> &r) {
      for (size_t i = 0; i + 1 < p.size(); i++) bone(p[i], p[i + 1], r[i], r[i + 1]);
      return *this;
    }
    static float dist(const Lump &q, vec3 p) {
      if (q.bone) {
        const vec3 e = q.b - q.a, w = p - q.a;
        const float t = sat(dot(w, e) / std::max(1e-6f, dot(e, e)));
        return len(w - e * t) - lerp(q.r.x, q.r.y, t);
      }
      const vec3 v = qrot(q.q, p - q.a), s{v.x / q.r.x, v.y / q.r.y, v.z / q.r.z}, g{s.x / q.r.x, s.y / q.r.y, s.z / q.r.z};
      const float n = len(s), m = len(g);
      return m < 1e-5f ? -std::min(q.r.x, std::min(q.r.y, q.r.z)) : n * (n - 1) / m;
    }
    float at(vec3 p, vec3 *col = nullptr) const {
      float d = 1e9f, best = 1e9f;
      for (auto &q : l) {
        const float e = dist(q, p), h = std::max(q.k - fabsf(d - e), 0.f) / q.k;
        if (col && e < best) best = e, *col = q.col;
        d = std::min(d, e) - h * h * q.k * .25f;
      }
      return d;
    }
    void skin(MB &m, float c, Finish f) const {  // c: size of a facet
      vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
      auto grow = [&](vec3 p, float r) {
        lo = {std::min(lo.x, p.x - r), std::min(lo.y, p.y - r), std::min(lo.z, p.z - r)};
        hi = {std::max(hi.x, p.x + r), std::max(hi.y, p.y + r), std::max(hi.z, p.z + r)};
      };
      for (auto &q : l)
        if (q.bone)
          grow(q.a, q.r.x + q.k * .3f), grow(q.b, q.r.y + q.k * .3f);
        else
          grow(q.a, std::max(q.r.x, std::max(q.r.y, q.r.z)) + q.k * .3f);
      lo = lo - vec3{c, c, c} * 1.5f;
      constexpr int B = 4;  // blocks far from the surface are passed over
      auto cells = [&](float a, float b) { return ((int)((b - a) / c) / B + 1) * B; };
      const int nx = cells(lo.x, hi.x + c * 1.5f), ny = cells(lo.y, hi.y + c * 1.5f), nz = cells(lo.z, hi.z + c * 1.5f), sx = nx + 1, sy = ny + 1;
      std::vector<float> d((size_t)sx * sy * (nz + 1), 1);
      std::vector<int> id((size_t)sx * sy * (nz + 1), -1);
      auto ix = [&](int x, int y, int z) { return ((size_t)z * sy + y) * sx + x; };
      auto pt = [&](float x, float y, float z) { return lo + vec3{x, y, z} * c; };
      std::vector<std::array<int, 3>> near;
      for (int z = 0; z < nz; z += B)
        for (int y = 0; y < ny; y += B)
          for (int x = 0; x < nx; x += B) {
            const float e = at(pt(x + B * .5f, y + B * .5f, z + B * .5f));
            const bool on = fabsf(e) < c * B * 1.6f;
            if (on) near.push_back({x, y, z});
            if (on || e < 0)
              for (int k = 0; k <= B; k++)
                for (int j = 0; j <= B; j++)
                  for (int i = 0; i <= B; i++)
                    if (float &v = d[ix(x + i, y + j, z + k)]; v == 1) v = on ? at(pt((float)x + i, (float)y + j, (float)z + k)) : -1;
          }
      const Finish keep = m.st;
      for (auto &o : near)
        for (int n = 0; n < B * B * B; n++) {
          const int x = o[0] + n % B, y = o[1] + n / B % B, z = o[2] + n / B / B;
          vec3 s{};
          int hits = 0;
          float v[8];
          for (int k = 0; k < 8; k++) v[k] = d[ix(x + (k & 1), y + (k >> 1 & 1), z + (k >> 2))];
          for (int a = 0; a < 8; a++)
            for (int e = 1; e < 8; e <<= 1)
              if (!(a & e) && (v[a] < 0) != (v[a | e] < 0)) {
                const float t = v[a] / (v[a] - v[a | e]);
                s += vec3{(float)(a & 1), (float)(a >> 1 & 1), (float)(a >> 2)} + vec3{e == 1 ? t : 0, e == 2 ? t : 0, e == 4 ? t : 0};
                hits++;
              }
          if (!hits) continue;
          s = s / (float)hits;
          const vec3 p = pt(x + s.x, y + s.y, z + s.z);
          vec3 col;
          const float h = .015f, q0 = at(p, &col);
          const vec3 g{at(p + vec3{h, 0, 0}) - q0, at(p + vec3{0, h, 0}) - q0, at(p + vec3{0, 0, h}) - q0};
          m.st = f;
          col = lerp(vec3{1, .93f, .84f} * dot(col, vec3{.3f, .59f, .11f}), col, lerp(.72f, 1.f, sat((tone - .62f) / .38f))) * tone;
          m.st.col = col * (1 + grain * sinf(p.x * 47 + 3 * sinf(p.y * 7)) * sinf(p.z * 41 + 2.5f * sinf(p.y * 9 + 1)) - grain * .5f * sat(-norm(g).y));
          id[ix(x, y, z)] = (int)m.vert(p, norm(g), {p.x + p.z, p.y});
        }
      m.st = keep;
      for (auto &o : near)
        for (int n = 0; n < B * B * B; n++) {
          const int x = o[0] + n % B, y = o[1] + n / B % B, z = o[2] + n / B / B;
          const bool in = d[ix(x, y, z)] < 0;
          for (int a = 0; a < 3; a++) {
            const int i = a == 0, j = a == 1, k = a == 2;
            if (in == (d[ix(x + i, y + j, z + k)] < 0)) continue;
            const int u[3] = {k, i, j}, w[3] = {j, k, i};  // the two axes across, in turn
            if (x < u[0] + w[0] || y < u[1] + w[1] || z < u[2] + w[2]) continue;
            const int q[4] = {id[ix(x, y, z)], id[ix(x - u[0], y - u[1], z - u[2])], id[ix(x - u[0] - w[0], y - u[1] - w[1], z - u[2] - w[2])], id[ix(x - w[0], y - w[1], z - w[2])]};
            if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[3] < 0) continue;
            if (in)
              m.tri(q[0], q[1], q[2]), m.tri(q[0], q[2], q[3]);
            else
              m.tri(q[0], q[2], q[1]), m.tri(q[0], q[3], q[2]);
          }
        }
    }
  };
  static Finish varnish() { return S(0xffffff, M_PLAIN, .55f); }
  static mat4 sized(const mat4 &X, vec3 o, float s, float yaw = 0) {
    mat4 k;
    k.m[0] = k.m[5] = k.m[10] = s;
    return X * mAt(o, yaw) * k;
  }
  static void hoop(MB &m, vec3 c, vec3 axis, float R, float r, int seg = 20, int sub = 6) {
    const vec3 n = norm(axis), u = norm(fabsf(n.y) < .9f ? cross(n, vec3{0, 1, 0}) : cross(n, vec3{1, 0, 0})), w = cross(n, u);
    const uint32_t b = (uint32_t)m.out->v.size();
    for (int i = 0; i <= seg; i++) {
      const vec3 o = u * cosf(TAU * i / seg) + w * sinf(TAU * i / seg);
      for (int j = 0; j <= sub; j++) {
        const vec3 q = o * cosf(TAU * j / sub) + n * sinf(TAU * j / sub);
        m.vert(c + o * R + q * r, q, {TAU * R * i / seg, r * TAU * j / sub});
      }
    }
    for (int i = 0; i < seg; i++)
      for (int j = 0; j < sub; j++) {
        const uint32_t k = b + i * (sub + 1) + j;
        m.tri(k, k + sub + 1, k + sub + 2);
        m.tri(k, k + sub + 2, k + 1);
      }
  }
  static void eyes(MB &m, vec3 p, float r) {
    m.st = S(0x120d0a, M_PLAIN, .12f);
    for (float s : {-1.f, 1.f}) m.ball({p.x, p.y, p.z * s}, {r, r, r}, 8, 5);
  }
  static void slabRock(MB &m, float a, float b, float h, unsigned col, int seed) {  // a flat stone, rough at the rim
    Rng r(seed);
    std::vector<vec3> t, f;
    const int n = 11;
    for (int i = 0; i < n; i++) {
      const float q = TAU * i / n, k = r.r(.93f, 1.1f), c = cosf(q), s = sinf(q), p = powf(powf(fabsf(c), 3.f) + powf(fabsf(s), 3.f), -1 / 3.f) * k;
      f.push_back({a * c * p * 1.05f, -.3f, b * s * p * 1.05f});
      t.push_back({a * c * p, h * r.r(.94f, 1), b * s * p});
    }
    m.st = S(col, M_PLAIN, .9f);
    for (int i = 0; i < n; i++) {
      const int j = (i + 1) % n;
      m.st.col = rgb(col) * r.r(.8f, .95f);
      m.quad(f[j], f[i], t[i], t[j]);
      m.st.col = rgb(col);
      m.quad({0, h, 0}, t[j], t[i], t[i]);
    }
  }
  static constexpr unsigned OAK = 0x583f2c, OAK_DARK = 0x33251e, OAK_LIGHT = 0x866a48;
  // On his hind legs, 1.93 m. hand[0] is the left one (z < 0).
  static void bearClay(Clay &c, vec3 h0, vec3 h1, vec3 e0, vec3 e1, unsigned fur, bool foot = false) {
    c.ink = rgb(fur);
    for (float s : {-1.f, 1.f}) {
      const bool up = foot && s > 0;  // one foot on a stump
      c.k = .09f;
      if (up)
        c.limb({{.02f, .72f, .16f}, {.36f, .74f, .22f}, {.42f, .42f, .22f}}, {.17f, .14f, .11f}).ball({.5f, .36f, .22f}, {.19f, .07f, .1f});
      else
        c.bone({0, .72f, s * .16f}, {.02f, .1f, s * .2f}, .18f, .12f).ball({.1f, .06f, s * .2f}, {.2f, .08f, .11f});
    }
    c.k = .14f;
    c.ball({.03f, .95f, 0}, {.31f, .35f, .3f}).ball({0, 1.27f, 0}, {.25f, .28f, .28f}).bone({0, 1.4f, 0}, {.03f, 1.62f, 0}, .17f, .17f);
    c.k = .05f;
    c.ball({.04f, 1.68f, 0}, {.2f, .185f, .19f}).bone({.14f, 1.63f, 0}, {.29f, 1.615f, 0}, .1f, .075f);
    for (float s : {-1.f, 1.f}) c.ball({-.03f, 1.86f, s * .155f}, {.045f, .075f, .075f});
    c.limb({{0, 1.38f, -.24f}, e0, h0}, {.12f, .095f, .075f}).ball(h0, {.09f, .09f, .09f});
    c.limb({{0, 1.38f, .24f}, e1, h1}, {.12f, .095f, .075f}).ball(h1, {.09f, .09f, .09f});
  }
  static void bearFace(MB &m) {
    eyes(m, {.205f, 1.725f, .08f}, .026f);
    m.ball({.365f, 1.65f, 0}, {.035f, .035f, .045f}, 8, 5);
    m.box({.33f, 1.575f, 0}, {.03f, .008f, .045f});
  }
  static void owlClay(Clay &c) {  // 1 m high, wings apart
    c.k = .07f;
    c.ink = rgb(OAK_DARK);
    c.ball({0, .42f, 0}, {.23f, .38f, .25f}).bone({-.12f, .3f, 0}, {-.3f, .0f, 0}, .12f, .07f);
    c.ink = rgb(OAK_LIGHT);
    c.ball({.09f, .42f, 0}, {.17f, .28f, .17f});
    c.ink = rgb(OAK);
    c.ball({.02f, .84f, 0}, {.2f, .19f, .22f});
    c.k = .03f;
    for (float s : {-1.f, 1.f}) c.bone({.03f, .97f, s * .13f}, {.02f, 1.1f, s * .19f}, .06f, .02f);
    c.ink = rgb(OAK_LIGHT);
    for (float s : {-1.f, 1.f}) c.ball({.17f, .87f, s * .09f}, {.05f, .09f, .09f});
  }
  static void owlFace(MB &m) {
    eyes(m, {.215f, .88f, .09f}, .042f);
    m.st = S(0x9a7038, M_PLAIN, .45f);
    m.cyl({.19f, .83f, 0}, {.3f, .75f, 0}, .04f, .005f, 6);
  }
  static void letterL(MB &m, float x, float y, float h) {
    m.st = S(0x2a1a12, M_PLAIN, .6f);
    m.bbox({x, y, h * .16f}, {x + .02f, y + h, h * .32f});
    m.bbox({x, y, -h * .3f}, {x + .02f, y + h * .17f, h * .32f});
  }
  // ---- leaves and trees of painted steel ----
  static void steelLeaf(MB &m, vec3 p, vec3 along, vec3 across, float s, int kind) {
    static const std::vector<vec2> half[] = {
        {{0, .03f}, {.14f, .05f}, {.1f, .27f}, {.24f, .2f}, {.32f, .1f}, {.38f, .42f}, {.5f, .34f}, {.54f, .12f}, {.7f, .32f}, {.77f, .2f}, {.78f, .09f}, {.9f, .13f}, {1, 0}},  // red oak
        {{0, .02f}, {.02f, .24f}, {.17f, .24f}, {.3f, .54f}, {.4f, .44f}, {.56f, .54f}, {.55f, .3f}, {.62f, .17f}, {.8f, .22f}, {.86f, .1f}, {1, 0}},                               // maple
        {{0, .02f}, {.15f, .17f}, {.4f, .3f}, {.65f, .25f}, {.85f, .1f}, {1, 0}}};
    const auto &h = half[kind];
    const vec3 n = norm(cross(along, across));
    std::vector<vec3> q;
    auto put = [&](vec2 v, float g) { q.push_back(p + along * (v.x * s) + across * (v.y * g * s) + n * ((fabsf(v.y) * .35f - v.x * v.x * .18f) * s)); };
    for (auto &v : h) put(v, 1);
    for (size_t i = h.size() - 1; i-- > 0;) put(h[i], -1);
    const vec3 c = p + along * (.48f * s) - n * (.04f * s);
    for (float g : {1.f, -1.f}) {
      const uint32_t b = m.vert(c, n * g, {0, 0});
      for (auto &v : q) m.vert(v + n * (g * .004f), n * g, {0, 0});
      for (uint32_t i = 0; i < q.size(); i++) {
        const uint32_t a = b + 1 + i, e = b + 1 + (i + 1) % (uint32_t)q.size();
        g > 0 ? m.tri(b, e, a) : m.tri(b, a, e);
      }
    }
  }
  static void steelTree(MB &m, unsigned paint, float h, float r, int kind, float leaf, int leaves, int seed) {  // kind: 0 oak with acorns, 1 maple, 2 round leaves, 3 pine
    Rng g(seed);
    m.st = S(paint, M_PLAIN, .32f);
    const float lean = g.r(-.12f, .12f);
    auto mid = [&](float t) { return vec3{lean * sinf(t * 4) * .6f, h * .93f * t, lean * t * t}; };
    for (int i = 0; i < 6; i++) m.cyl(mid(i / 6.f), mid((i + 1) / 6.f), r * (1 - .8f * i / 6), r * (1 - .8f * (i + 1) / 6), 10, false);
    m.cyl({0, -.3f, 0}, {0, .02f, 0}, r * 1.15f, r * 1.05f, 10, false);
    std::vector<std::pair<vec3, vec3>> tip;
    const bool fork = kind == 1;  // the maples part low down into a few steep stems
    const int n = fork ? 6 : 9;
    for (int i = 0; i < n; i++) {
      const float k = i / (n - 1.f), t = lerp(fork ? .36f : .46f, .97f, k), a = i * 2.4f + g.r(-.3f, .3f), L = h * lerp(fork ? .4f : .3f, .11f, k) * g.r(.85f, 1.15f), w = r * lerp(fork ? .7f : .42f, .2f, k), up = fork ? .5f : .22f;
      const vec3 o{cosf(a), 0, sinf(a)}, p0 = mid(t), p1 = p0 + o * (L * (fork ? .34f : .5f)) + vec3{0, L * up, 0}, p2 = p1 + o * (L * .32f) + vec3{0, L * .42f, 0}, p3 = p2 + o * (L * .08f) + vec3{0, L * .4f, 0};
      m.cyl(p0, p1, w, w * .7f, 6, false), m.cyl(p1, p2, w * .7f, w * .45f, 6, false), m.cyl(p2, p3, w * .45f, w * .15f, 5, false);
      const vec3 s{-o.z, 0, o.x}, q = p1 + (o * .45f + s * (i & 1 ? .5f : -.5f) + vec3{0, .3f, 0}) * (L * .5f);
      m.cyl(p1, q, w * .5f, w * .15f, 5, false);
      const vec3 q2 = p2 + (o * .3f - s * (i & 1 ? .5f : -.5f) + vec3{0, .4f, 0}) * (L * .3f);
      m.cyl(p2, q2, w * .35f, w * .12f, 4, false);
      tip.push_back({p2, o}), tip.push_back({q, norm(o + s * (i & 1 ? .8f : -.8f))}), tip.push_back({p3, o});
    }
    if (kind == 3) {
      for (auto &q : tip)
        for (int i = 0; i < 11; i++) {
          vec3 d = g.dir();
          d = norm(d + q.second * .5f + vec3{0, .25f, 0});
          m.cyl(q.first, q.first + d * leaf, .016f, .008f, 3, false);
        }
      return;
    }
    for (int i = 0; i < leaves; i++) {
      const auto &q = tip[(size_t)(i * 7 + 1) % tip.size()];
      const vec3 al = norm(q.second + vec3{0, g.r(-.9f, .6f), 0} + g.dir() * .3f), ac = norm(cross(norm(vec3{-q.second.z, 0, q.second.x} + g.dir() * .6f), al));  // upright, or they are seen edge on
      steelLeaf(m, q.first, al, ac, leaf * g.r(.85f, 1.15f), kind);
    }
    if (kind == 0)
      for (int i = 0; i < 3; i++) {
        const vec3 p = tip[(size_t)(i * 8 + 3) % tip.size()].first;
        m.cyl(p, p - vec3{0, .1f, 0}, .012f, .012f, 4, false);
        m.ball(p - vec3{0, .17f, 0}, {.13f, .08f, .13f}, 10, 5);
        m.ball(p - vec3{0, .28f, 0}, {.105f, .17f, .105f}, 10, 6);
      }
  }
  void oddOne(const Odd &o, const mat4 &X) {
    MB m = mb();
    m.X = X;
    Clay c;
    const Finish V = varnish();
    const unsigned ROCK = 0xc6baa8;
    switch (o.kind) {
      case OD_SQUIRREL: {
        slabRock(m, .85f, .62f, .12f, ROCK, 1);
        m.st = S(OAK_DARK, M_PLAIN, .6f);
        m.bbox({-.62f, .1f, -.42f}, {.2f, .4f, .42f});
        c.ink = rgb(OAK);
        c.k = .1f;
        c.ball({-.12f, .82f, 0}, {.36f, .46f, .35f}).bone({-.08f, .85f, 0}, {.04f, 1.3f, 0}, .29f, .22f);
        for (float s : {-1.f, 1.f}) {
          c.k = .05f;
          c.ball({.0f, .62f, s * .28f}, {.33f, .27f, .17f}).ball({.3f, .46f, s * .26f}, {.24f, .07f, .1f});
        }
        c.k = .06f;
        c.ball({.1f, 1.58f, 0}, {.29f, .25f, .25f}).ball({.36f, 1.49f, 0}, {.15f, .12f, .13f});
        for (float s : {-1.f, 1.f}) c.bone({-.02f, 1.76f, s * .15f}, {-.05f, 2.03f, s * .19f}, .085f, .02f);
        c.limb({{.06f, 1.2f, -.23f}, {.36f, .98f, -.33f}, {.42f, 1.33f, -.17f}}, {.1f, .08f, .06f}).ball({.44f, 1.37f, -.15f}, {.07f, .08f, .06f});
        c.limb({{.06f, 1.2f, .23f}, {.34f, .97f, .33f}, {.6f, 1.12f, .22f}}, {.1f, .08f, .06f}).ball({.62f, 1.13f, .2f}, {.07f, .06f, .06f});
        c.ink = rgb(0x5c3c26);  // the tail, as high as the head and curled over
        c.k = .12f;
        c.limb({{-.4f, .5f, 0}, {-.66f, .8f, 0}, {-.7f, 1.3f, 0}, {-.56f, 1.75f, 0}, {-.66f, 2.08f, 0}, {-.84f, 2.1f, 0}}, {.14f, .24f, .29f, .26f, .17f, .09f});
        c.skin(m, .036f, V);
        eyes(m, {.33f, 1.62f, .13f}, .04f);
        m.ball({.51f, 1.51f, 0}, {.03f, .03f, .04f}, 8, 5);
        m.st = S(0x553824, M_PLAIN, .5f);  // flat cap, of the same trunk
        m.ball({.1f, 1.76f, 0}, {.3f, .1f, .265f}, 16, 8);
        m.ball({.36f, 1.7f, 0}, {.2f, .025f, .2f}, 14, 6);
        static const unsigned book[] = {0x4a3022, 0x6e482c, 0x553824, 0x7a5434, 0x4a3022};
        for (int i = 0; i < 5; i++) {
          const float y = .12f + i * .155f, s = i & 1 ? .02f : -.02f;
          m.st = S(book[i], M_PLAIN, .6f);
          m.bbox({.45f + s, y, -.26f}, {.86f + s, y + .025f, .26f}), m.bbox({.45f + s, y + .125f, -.26f}, {.86f + s, y + .15f, .26f}), m.bbox({.84f + s, y, -.26f}, {.87f + s, y + .15f, .26f});
          m.st = S(0x94714a, M_PLAIN, .7f);
          m.bbox({.46f + s, y + .025f, -.245f}, {.84f + s, y + .125f, .245f});
        }
        m.st = S(OAK_DARK, M_PLAIN, .5f);  // adding machine with a roll of paper
        m.bbox({.46f, .895f, -.2f}, {.84f, 1.0f, .16f});
        m.cyl({.8f, 1.04f, -.18f}, {.8f, 1.04f, .14f}, .05f, .05f, 10);
        m.cyl({.62f, .96f, .16f}, {.62f, .96f, .23f}, .02f, .02f, 6), m.cyl({.62f, .96f, .22f}, {.62f, 1.1f, .22f}, .018f, .018f, 6);
        m.st = S(0x94714a, M_PLAIN, .7f);
        m.quad({.86f, .95f, .1f}, {.86f, .95f, -.14f}, {.84f, 1.07f, -.14f}, {.84f, 1.07f, .1f});
        m.st = S(OAK_LIGHT, M_PLAIN, .5f);
        for (int i = 0; i < 9; i++) m.box({.53f + i % 3 * .075f, 1.01f, -.12f + i / 3 * .1f}, {.022f, .02f, .028f});
        lumpSolid(X, {-.9f, 0, -.5f}, {.88f, 1.9f, .5f}, SF_WOOD);
        break;
      }
      case OD_BEAVER: {
        m.st = S(0xd8d4ca, M_PLAIN, .9f);  // bed of pebbles
        m.ball({0, 0, 0}, {1.5f, .06f, 1}, 24, 6);
        Rng r(5);
        for (int i = 0; i < 90; i++) {
          const float a = r.r(0, TAU), k = sqrtf(r.r(.3f, 1)), q = r.r(.05f, .09f);
          m.st.col = rgb(0xe2ded4) * r.r(.72f, 1);
          m.ball({1.45f * k * cosf(a), .05f, .95f * k * sinf(a)}, {q, q * .7f, q * .8f}, 5, 3);
        }
        slabRock(m, .95f, .34f, .16f, OAK_DARK, 3);
        c.ink = rgb(0x4a3026);
        c.k = .1f;
        c.ball({-.16f, .6f, 0}, {.27f, .36f, .26f}).bone({-.13f, .75f, 0}, {-.04f, 1.18f, 0}, .23f, .17f);
        c.k = .05f;
        for (float s : {-1.f, 1.f}) c.ball({-.08f, .42f, s * .18f}, {.2f, .22f, .13f}).ball({.1f, .2f, s * .17f}, {.19f, .05f, .09f});
        c.ball({.02f, 1.34f, 0}, {.2f, .165f, .17f}).ball({.17f, 1.29f, 0}, {.11f, .095f, .11f});
        for (float s : {-1.f, 1.f}) {
          c.ball({-.08f, 1.47f, s * .13f}, {.03f, .05f, .045f});
          c.limb({{-.02f, 1.08f, s * .17f}, {.12f, .86f, s * .24f}, {.31f, .95f, s * .17f}}, {.08f, .065f, .05f});
        }
        c.ink = rgb(0x3a241a);  // the paddle of a tail
        c.bone({-.3f, .4f, 0}, {-.5f, .36f, 0}, .11f, .08f).ball({-.7f, .62f, 0}, {.36f, .055f, .2f}, {-.35f, 1, 0});
        c.skin(m, .032f, V);
        for (int i = 0; i < 4; i++) {
          m.st = S(0x24160f, M_PLAIN, .6f);
          const vec3 p = vec3{-.7f, .62f, 0} + norm(vec3{-.35f, 1, 0}) * (-.2f + i * .13f);
          m.cyl(p + vec3{-.05f, -.02f, -.15f}, p + vec3{-.05f, -.02f, .15f}, .012f, .012f, 4);
        }
        eyes(m, {.14f, 1.38f, .105f}, .024f);
        m.ball({.28f, 1.32f, 0}, {.025f, .025f, .035f}, 8, 5);
        m.st = S(0xb09468, M_PLAIN, .5f);
        m.bbox({.25f, 1.15f, -.035f}, {.275f, 1.225f, .035f});
        m.st = S(0x3c5a48, M_PLAIN, .15f);  // the tile he measures
        m.bbox({.3f, .84f, -.2f}, {.335f, 1.14f, .2f});
        m.st = S(OAK, M_PLAIN, .5f);
        m.cyl({.62f, .12f, 0}, {.61f, .9f, .01f}, .185f, .165f, 14, false), m.cyl({.61f, .9f, .01f}, {.63f, 1.55f, 0}, .165f, .15f, 14, false);
        m.st = S(OAK_LIGHT, M_PLAIN, .6f);
        m.ball({.63f, 1.55f, 0}, {.15f, .07f, .15f}, 12, 5);
        m.ball({.47f, 1.2f, .05f}, {.03f, .05f, .04f}, 7, 4);
        m.st = S(0x7a2c20, M_PLAIN, .5f);
        for (float s : {-1.f, 1.f}) m.box({.61f, .72f, s * .175f}, {.1f, .12f, .02f});
        lumpSolid(X, {-.95f, 0, -.3f}, {.8f, 1.5f, .3f}, SF_WOOD);
        break;
      }
      case OD_SASQUATCH: {
        slabRock(m, .72f, .8f, .22f, ROCK, 7);
        m.st = S(OAK_DARK, M_PLAIN, .7f);
        m.bbox({-.42f, .22f, -.5f}, {.38f, .9f, .5f});
        m.st = S(OAK, M_PLAIN, .55f);  // an amplifier with ribs all round
        for (int i = 0; i < 15; i++) {
          const float z = -.49f + i * .07f;
          m.cyl({.38f, .23f, z}, {.38f, .88f, z}, .03f, .03f, 6, false), m.cyl({-.42f, .23f, z}, {-.42f, .88f, z}, .03f, .03f, 6, false);
          if (i < 12)
            for (float s : {-.5f, .5f}) m.cyl({-.4f + i * .068f, .23f, s}, {-.4f + i * .068f, .88f, s}, .03f, .03f, 6, false);
        }
        m.bbox({-.46f, .86f, -.54f}, {.42f, .92f, .54f});
        MB f = mb();
        f.X = sized(X, {0, .92f, 0}, 1);
        c.ink = rgb(OAK);
        c.grain = .26f;
        for (float s : {-1.f, 1.f}) {
          c.k = .07f;
          c.limb({{0, .92f, s * .12f}, {.05f, .5f, s * .19f}, {0, .1f, s * .22f}}, {.16f, .13f, .1f}).ball({.12f, .07f, s * .24f}, {.25f, .08f, .12f});
          for (int t = 0; t < 4; t++) c.ball({.35f, .05f, s * .24f + (t - 1.5f) * .055f}, {.05f, .04f, .03f});
        }
        c.k = .13f;
        c.bone({0, .92f, 0}, {.01f, 1.15f, 0}, .19f, .2f).ball({.02f, 1.36f, 0}, {.2f, .22f, .29f});
        c.k = .08f;
        for (float s : {-1.f, 1.f}) c.ball({0, 1.48f, s * .29f}, {.13f, .12f, .13f});
        c.limb({{0, 1.48f, .32f}, {.03f, 1.56f, .62f}, {.05f, 2.02f, .62f}}, {.12f, .1f, .07f});  // the arm in the air
        c.k = .025f;
        c.ink = rgb(OAK_DARK);
        c.ball({.06f, 2.12f, .62f}, {.06f, .09f, .085f});
        c.bone({.06f, 2.17f, .555f}, {.05f, 2.34f, .53f}, .034f, .026f).bone({.06f, 2.17f, .685f}, {.05f, 2.31f, .72f}, .034f, .026f).bone({.09f, 2.1f, .54f}, {.13f, 2.17f, .5f}, .032f, .025f);
        c.ink = rgb(OAK);
        c.k = .08f;
        c.limb({{0, 1.46f, -.32f}, {.02f, 1.12f, -.5f}, {.3f, 1.12f, -.44f}}, {.12f, .1f, .07f}).ball({.32f, 1.13f, -.42f}, {.07f, .07f, .07f});
        c.k = .05f;
        c.ball({.03f, 1.82f, 0}, {.18f, .2f, .16f}).bone({0, 1.55f, 0}, {.02f, 1.75f, 0}, .13f, .13f);
        c.ink = rgb(OAK_DARK);  // long hair and a beard
        c.ball({-.05f, 1.86f, 0}, {.19f, .22f, .2f});
        for (float s : {-1.f, 1.f}) c.limb({{.0f, 1.9f, s * .16f}, {0, 1.65f, s * .22f}, {.06f, 1.42f, s * .21f}}, {.09f, .09f, .04f});
        c.bone({.15f, 1.7f, 0}, {.17f, 1.55f, 0}, .08f, .03f);
        c.ink = rgb(0x86603c);
        c.k = .02f;
        c.ball({.13f, 1.83f, 0}, {.085f, .12f, .115f}).ball({.21f, 1.81f, 0}, {.04f, .035f, .045f});
        c.skin(f, .034f, V);
        eyes(f, {.205f, 1.87f, .05f}, .02f);
        f.st = S(OAK_DARK, M_PLAIN, .6f);
        f.box({.2f, 1.905f, 0}, {.03f, .015f, .1f});
        f.st = S(0xb09468, M_PLAIN, .5f);
        f.box({.215f, 1.745f, 0}, {.02f, .018f, .06f});
        // the saw he plays: a body like a flying V, the bar for a neck
        const vec3 a{.33f, .86f, .12f}, b{.36f, 1.2f, -.62f}, d = norm(b - a), n = norm(vec3{1, 0, .1f});
        f.X = f.X * mTrans(a) * mQuat(qbasis(d, n));
        f.st = S(OAK_LIGHT, M_PLAIN, .4f);
        for (float s : {-1.f, 1.f}) {
                    std::vector<vec2> v = {{.12f, 0}, {.06f, s * .09f}, {-.4f, s * .27f}, {-.38f, s * .13f}, {-.1f, 0}};
          if (s < 0) std::reverse(v.begin(), v.end());
          for (float y : {.05f, -.02f})
            for (size_t i = 1; i + 1 < v.size(); i++) {
              const vec3 p{v[0].x, y, v[0].y}, q{v[i].x, y, v[i].y}, r{v[i + 1].x, y, v[i + 1].y};
              y > 0 ? f.quad(p, r, q, q) : f.quad(p, q, r, r);
            }
          for (size_t i = 0; i < v.size(); i++) {
            const vec2 p = v[i], q = v[(i + 1) % v.size()];
            f.quad({p.x, .05f, p.y}, {q.x, .05f, q.y}, {q.x, -.02f, q.y}, {p.x, -.02f, p.y});
          }
        }
        f.st = S(0x9aa0a4, M_METAL, .35f, 0, .5f);
        f.bbox({.08f, 0, -.045f}, {.86f, .03f, .045f});
        f.st = S(0x2a2624, M_PLAIN, .6f);
        for (float s : {-1.f, 1.f})
          for (int i = 0; i < 12; i++) f.box({.13f + i * .062f, .015f, s * .052f}, {.018f, .02f, .01f});
        lumpSolid(X, {-.5f, 0, -.55f}, {.5f, 2.9f, .55f}, SF_WOOD);
        break;
      }
      case OD_HONEY: {
        slabRock(m, .6f, .6f, .1f, ROCK, 9);
        c.ink = rgb(0x94714a);  // a trunk like a rope of honey
        c.k = .05f;
        for (int i = 0; i < 14; i++) {
          const float a = i * .55f, b = a + .55f, y = .1f + i * .115f;
          for (float s : {0.f, PI * 2 / 3, PI * 4 / 3}) c.bone({-.14f + .17f * cosf(a + s), y, .17f * sinf(a + s)}, {-.14f + .17f * cosf(b + s), y + .115f, .17f * sinf(b + s)}, .13f, .13f);
        }
        c.skin(m, .045f, V);
        Clay q;
        bearClay(q, {.4f, 1.12f, -.2f}, {.2f, 1.75f, .34f}, {.2f, 1.05f, -.36f}, {.15f, 1.4f, .44f}, 0x5e3b26);
        q.k = .03f;  // the cub on his shoulder
        q.ink = rgb(OAK);
        q.ball({.14f, 1.98f, .34f}, {.12f, .15f, .12f}).ball({.17f, 2.17f, .34f}, {.1f, .095f, .1f}).ball({.26f, 2.15f, .34f}, {.06f, .045f, .045f}).ball({.14f, 2.26f, .27f}, {.03f, .04f, .04f}).ball({.14f, 2.26f, .41f}, {.03f, .04f, .04f});
        MB f = mb();
        f.X = sized(X, {.14f, .1f, 0}, .8f);
        q.skin(f, .038f, V);
        bearFace(f);
        Rng r(4);
        float y = 1.72f;
        static const unsigned book[] = {0x86603c, OAK_LIGHT, 0x6e482c, 0x94714a};
        for (int i = 0; i < 9; i++) {
          const float t = r.r(.09f, .14f), a = r.r(.2f, .27f), b = r.r(.26f, .32f);
          m.X = X * mAt({-.12f, y, 0}, r.r(-.35f, .35f));
          m.st = S(book[i % 4], M_PLAIN, .5f);
          m.bbox({-a, 0, -b}, {a, .02f, b}), m.bbox({-a, t - .02f, -b}, {a, t, b}), m.bbox({-a, 0, -b}, {-a + .025f, t, b});
          m.st = S(0x94714a, M_PLAIN, .7f);
          m.bbox({-a + .02f, .02f, -b + .02f}, {a - .02f, t - .02f, b - .02f});
          y += t;
        }
        m.X = X;
        const float y1 = y + .75f, y2 = y1 + .5f;
        m.st = S(OAK_LIGHT, M_PLAIN, .6f);
        m.bbox({-.34f, y, -.2f}, {-.02f, y1, .2f});
        m.st = S(0x8c6c44, M_PLAIN, .6f);
        m.bbox({-.36f, y1, -.24f}, {.06f, y2, .24f});
        letterL(m, .06f, y1 + .08f, .34f);
        for (int k = 0; k < 2; k++) {  // squirrels up the side
          Clay s;
          s.ink = rgb(0x5e3b26);
          s.k = .03f;
          s.ball({0, .16f, 0}, {.08f, .13f, .08f}).ball({.03f, .34f, 0}, {.075f, .07f, .065f}).ball({.1f, .32f, 0}, {.04f, .03f, .03f}).bone({.02f, .39f, .04f}, {.01f, .46f, .05f}, .02f, .01f).bone({.02f, .39f, -.04f}, {.01f, .46f, -.05f}, .02f, .01f);
          s.limb({{-.07f, .06f, 0}, {-.17f, .2f, 0}, {-.13f, .4f, 0}, {-.2f, .5f, 0}}, {.05f, .08f, .07f, .03f});
          f.X = sized(X, k ? vec3{-.14f, y + .16f, .27f} : vec3{.06f, y + .12f, -.02f}, 1, k ? PI / 2 : .9f);
          s.skin(f, .028f, V);
          eyes(f, {.09f, .36f, .045f}, .012f);
        }
        Clay w;
        owlClay(w);
        w.ink = rgb(OAK_DARK);
        w.k = .04f;
        for (float s : {-1.f, 1.f}) w.ball({-.03f, .42f, s * .23f}, {.15f, .32f, .07f});
        f.X = sized(X, {-.14f, y2 + .02f, 0}, .66f);
        w.skin(f, .045f, V);
        owlFace(f);
        lumpSolid(X, {-.45f, 0, -.42f}, {.42f, 4.2f, .42f}, SF_WOOD);
        break;
      }
      case OD_BEAR: {
        slabRock(m, .85f, .7f, .22f, ROCK, 11);
        m.st = S(OAK, M_PLAIN, .7f);
        m.cyl({.58f, .2f, .27f}, {.58f, .62f, .27f}, .24f, .2f, 12);
        m.st = S(OAK_LIGHT, M_PLAIN, .7f);
        m.cyl({.58f, .62f, .27f}, {.58f, .635f, .27f}, .19f, .19f, 12);
        MB f = mb();
        f.X = sized(X, {0, .22f, 0}, 1.13f);
        const vec3 h0{.12f, .98f, -.4f}, h1{.62f, 1.2f, .62f}, e0{-.08f, 1.05f, -.45f}, e1{.18f, 1.17f, .5f};
        bearClay(c, h0, h1, e0, e1, OAK, true);
        c.ink = rgb(0x3a2620);  // tail coat, open in front
        c.k = .05f;
        c.ball({-.05f, 1.2f, 0}, {.27f, .36f, .33f});
        c.limb({{0, 1.38f, -.24f}, e0, lerp(e0, h0, .8f)}, {.14f, .12f, .1f}).limb({{0, 1.38f, .24f}, e1, lerp(e1, h1, .8f)}, {.14f, .12f, .1f});
        for (float s : {-1.f, 1.f}) c.limb({{-.18f, .98f, s * .13f}, {-.3f, .62f, s * .14f}, {-.33f, .34f, s * .12f}}, {.15f, .11f, .05f});
        c.ink = rgb(0xa88a60);
        c.k = .02f;
        c.ball({.13f, 1.22f, 0}, {.135f, .27f, .13f});
        c.skin(f, .034f, V);
        bearFace(f);
        f.st = S(0x4e3022, M_PLAIN, .5f);
        for (float s : {-1.f, 1.f}) f.cyl({.25f, 1.47f, 0}, {.25f, 1.47f, s * .11f}, .02f, .055f, 8);
        f.st = S(0x2e201a, M_PLAIN, .4f);  // the hat
        f.cyl({.03f, 1.84f, 0}, {.03f, 1.865f, 0}, .29f, .29f, 20);
        f.cyl({.03f, 1.86f, 0}, {.02f, 2.2f, 0}, .175f, .2f, 18);
        f.st = S(0x4e3022, M_PLAIN, .5f);
        f.cyl({.03f, 1.866f, 0}, {.028f, 1.92f, 0}, .182f, .188f, 18, false);
        f.st = S(0x94714a, M_PLAIN, .4f);
        for (int i = 0; i < 3; i++) f.ball({.27f - i * .005f, 1.33f - i * .11f, 0}, {.016f, .016f, .016f}, 6, 4);
        lumpSolid(X, {-.6f, 0, -.55f}, {.75f, 2.6f, .6f}, SF_WOOD);
        break;
      }
      case OD_BAND: {
        for (int i = 0; i < 3; i++) {
          m.X = sized(X, {0, 0, (i - 1) * 1.85f}, 1, i * .4f);
          slabRock(m, .72f, i == 1 ? 1.05f : .78f, .3f, 0xdcd8cc, 20 + i);
        }
        MB f = mb();
        for (int i = 0; i < 2; i++) {  // the singer on their right, the guitar on their left
          Clay b;
          const float side = i ? -1.85f : 1.85f;
          m.X = sized(X, {0, .28f, side}, 1);
          m.st = S(OAK_DARK, M_PLAIN, .6f);
          m.cyl({0, 0, 0}, {0, .26f, 0}, .42f, .38f, 10);
          f.X = sized(X, {0, .52f, side}, .97f);
          if (i)
            bearClay(b, {.3f, 1.42f, -.6f}, {.34f, 1.0f, .1f}, {.12f, 1.12f, -.52f}, {.1f, 1.02f, .44f}, 0x7c5230);
          else
            bearClay(b, {.42f, 1.5f, -.05f}, {.36f, 1.08f, .1f}, {.22f, 1.18f, -.38f}, {.14f, 1.02f, .42f}, 0x845a34);
          b.skin(f, .036f, V);
          bearFace(f);
          if (i) {  // guitar across the belly
            f.X = f.X * mTrans({.37f, 1.0f, .12f}) * mQuat(qbasis(norm(vec3{-.04f, .52f, -.82f}), {1, 0, 0}));
            f.st = S(0x7c8a80, M_PLAIN, .35f);
            f.ball({-.1f, 0, 0}, {.19f, .045f, .17f}, 16, 6), f.ball({.12f, 0, 0}, {.14f, .045f, .13f}, 16, 6);
            f.cyl({.16f, 0, .1f}, {.3f, 0, .15f}, .035f, .015f, 6), f.cyl({.16f, 0, -.1f}, {.27f, 0, -.14f}, .035f, .015f, 6);
            f.st = S(0x2a1c14, M_PLAIN, .4f);
            f.bbox({.1f, .02f, -.032f}, {.88f, .055f, .032f});
            f.st = S(0x7c8a80, M_PLAIN, .35f);
            f.bbox({.86f, .01f, -.05f}, {1.04f, .05f, .05f});
            f.X = sized(X, {0, .52f, side}, .97f);
            f.st = S(0x14100e, M_PLAIN, .1f);  // dark glasses
            for (float s : {-1.f, 1.f}) f.ball({.215f, 1.73f, s * .08f}, {.03f, .045f, .065f}, 10, 6);
            f.cyl({.23f, 1.74f, -.1f}, {.23f, 1.74f, .1f}, .01f, .01f, 4);
          } else {
            f.st = S(0x8f9498, M_METAL, .35f, 0, .5f);
            f.cyl({.52f, -.2f, 0}, {.5f, 1.52f, 0}, .018f, .018f, 7), f.cyl({.52f, -.23f, 0}, {.52f, -.2f, 0}, .17f, .15f, 14);
            f.st = S(0x202224, M_METAL, .5f, 0, .3f);
            f.cyl({.5f, 1.5f, 0}, {.42f, 1.6f, 0}, .025f, .03f, 8), f.ball({.41f, 1.615f, 0}, {.05f, .05f, .05f}, 8, 6);
          }
        }
        Clay w;  // the owl behind the drums
        owlClay(w);
        w.k = .035f;
        for (float s : {-1.f, 1.f})
          for (int i = 0; i < 9; i++) {
            const float a = 1.05f - i * .19f, L = .88f - i * .05f;
            w.ink = rgb(i & 1 ? OAK : OAK_DARK);
            w.bone({-.05f, .66f - i * .03f, s * .18f}, {-.1f, .66f + sinf(a) * L, s * (.18f + cosf(a) * L)}, .085f, .075f);
          }
        f.X = sized(X, {-.35f, .4f, 0}, 1.25f);
        w.skin(f, .04f, V);
        owlFace(f);
        m.X = sized(X, {0, .3f, 0}, 1);
        auto drum = [&](vec3 a, vec3 b, float r) {
          m.st = S(OAK, M_PLAIN, .4f);
          m.cyl(a, b, r, r, 20, false);
          m.st = S(0xf0ece0, M_PLAIN, .7f);
          m.cyl(a, a + (b - a) * .02f, r * .95f, r * .95f, 20), m.cyl(b, b + (b - a) * .02f, r * .95f, r * .95f, 20);
          m.st = S(OAK_DARK, M_PLAIN, .5f);
          for (float t : {.04f, .96f}) hoop(m, lerp(a, b, t), b - a, r, .02f, 20, 4);
        };
        drum({.12f, .4f, 0}, {.52f, .4f, 0}, .38f);
        for (float s : {-1.f, 1.f}) {
          drum({.24f, .8f, s * .24f}, {.32f, 1.0f, s * .26f}, .19f);
          m.st = S(0xc8a24a, M_METAL, .3f, 0, .6f);
          m.cyl({.28f, 0, s * .78f}, {.28f, 1.12f, s * .78f}, .014f, .014f, 5);
          m.cyl({.28f, 1.12f, s * .78f}, {.29f, 1.15f, s * .78f}, .27f, .03f, 18), m.cyl({.28f, 1.1f, s * .78f}, {.28f, 1.12f, s * .78f}, .03f, .27f, 18);
        }
        lumpSolid(X, {-.7f, 0, -2.55f}, {.7f, .3f, 2.55f}, SF_CONCRETE);
        lumpSolid(X, {-.45f, 0, -2.3f}, {.5f, 2.3f, 2.3f}, SF_WOOD);
        break;
      }
      case OD_EAGLE: {
        slabRock(m, 1, .62f, .2f, ROCK, 31);
        c.k = .06f;  // dark rock
        c.ink = rgb(0x3e2a22);
        c.ball({-.2f, .42f, 0}, {.4f, .32f, .34f}).ball({-.3f, .68f, .08f}, {.24f, .2f, .22f}).ball({.16f, .32f, -.05f}, {.32f, .2f, .27f}).ball({-.12f, .28f, .14f}, {.4f, .2f, .26f});
        c.k = .09f;
        c.ink = rgb(0x563a26);
        c.bone({-.22f, 1.0f, 0}, {.06f, 1.62f, 0}, .25f, .22f).bone({.05f, 1.6f, 0}, {.12f, 1.95f, 0}, .18f, .14f);
        c.k = .03f;
        c.ink = rgb(0x432b1e);
        for (float s : {-1.f, 1.f}) {  // folded wings, feathers down to the tail
          for (int i = 0; i < 4; i++) {
            c.ink = rgb(i & 1 ? 0x432b1e : 0x5e4029);
            c.limb({{.02f - i * .07f, 1.68f - i * .05f, s * .23f}, {-.12f - i * .08f, 1.28f - i * .05f, s * .31f}, {-.36f - i * .07f, .92f + i * .03f, s * .2f}}, {.09f, .1f, .035f});
          }
          c.ink = rgb(0x6e482c);
          c.limb({{.1f, 1.62f, s * .22f}, {.36f, 1.62f, s * .27f}, {.52f, 1.84f, s * .25f}}, {.075f, .055f, .045f});  // to the handlebar
        }
        c.ink = rgb(0x4a2d1c);
        c.bone({-.36f, 1.0f, 0}, {-.86f, .84f, 0}, .14f, .1f).bone({-.36f, 1.0f, 0}, {-.82f, .86f, .14f}, .1f, .06f).bone({-.36f, 1.0f, 0}, {-.82f, .86f, -.14f}, .1f, .06f);
        c.ink = rgb(0x7a5638);  // paler wood, no paint
        c.k = .04f;
        c.ball({.14f, 2.08f, 0}, {.17f, .15f, .13f}).bone({.05f, 2.0f, 0}, {.08f, 1.82f, 0}, .13f, .15f);
        c.ink = rgb(0x94714a);
        c.k = .015f;
        c.limb({{.27f, 2.09f, 0}, {.38f, 2.07f, 0}, {.42f, 1.98f, 0}}, {.06f, .045f, .02f});
        c.skin(m, .034f, V);
        eyes(m, {.25f, 2.12f, .085f}, .02f);
        m.st = S(0x5e4029, M_PLAIN, .5f);
        m.box({.24f, 2.155f, 0}, {.05f, .012f, .1f});
        // the motorcycle under him, its front wheel in the air
        const vec3 h{1.16f, 1.86f, 0};
        m.st = S(0x2a1c16, M_PLAIN, .5f);
        hoop(m, h, {0, 0, 1}, .31f, .075f, 26, 8);
        m.st = S(0x8f9498, M_METAL, .3f, 0, .6f);
        hoop(m, h, {0, 0, 1}, .23f, .02f, 22, 5);
        m.cyl({h.x, h.y, -.1f}, {h.x, h.y, .1f}, .06f, .06f, 10);
        for (int i = 0; i < 8; i++) m.cyl(h, h + vec3{cosf(i * PI / 4), sinf(i * PI / 4), 0} * .23f, .011f, .011f, 4, false);
        for (float s : {-1.f, 1.f}) m.cyl(h + vec3{0, 0, s * .11f}, {.42f, 1.76f, s * .11f}, .03f, .04f, 8);
        m.cyl({.52f, 1.86f, -.3f}, {.52f, 1.86f, .3f}, .022f, .022f, 7);
        m.st = S(0x7a3a20, M_PLAIN, .3f);
        for (int i = 0; i < 7; i++) {  // fender
          const float a = -.5f + i * .36f, b = a + .36f, R = .41f;
          m.quad(h + vec3{cosf(a) * R, sinf(a) * R, .1f}, h + vec3{cosf(a) * R, sinf(a) * R, -.1f}, h + vec3{cosf(b) * R, sinf(b) * R, -.1f}, h + vec3{cosf(b) * R, sinf(b) * R, .1f});
          m.quad(h + vec3{cosf(a) * R, sinf(a) * R, -.1f} * .99f, h + vec3{cosf(a) * R, sinf(a) * R, .1f} * .99f, h + vec3{cosf(b) * R, sinf(b) * R, .1f} * .99f, h + vec3{cosf(b) * R, sinf(b) * R, -.1f} * .99f);
        }
        m.ball({.34f, 1.46f, 0}, {.13f, .26f, .12f}, 14, 8);  // tank
        m.st = S(0x8f9498, M_METAL, .35f, 0, .5f);
        m.ball({.6f, 1.72f, 0}, {.09f, .09f, .09f}, 10, 6);
        for (float s : {-1.f, 1.f}) m.cyl({.3f, 1.2f, s * .05f}, {.22f, 1.0f, s * .17f}, .08f, .08f, 10), m.cyl({.22f, 1.04f, s * .2f}, {-.4f, .8f, s * .3f}, .035f, .05f, 8);
        m.st = S(0x2a1c16, M_PLAIN, .5f);
        hoop(m, {.24f, .8f, 0}, {0, 0, 1}, .27f, .075f, 24, 8);
        m.st = S(0x8f9498, M_METAL, .3f, 0, .6f);
        hoop(m, {.24f, .8f, 0}, {0, 0, 1}, .19f, .02f, 20, 5);
        for (int i = 0; i < 6; i++) m.cyl({.24f, .8f, 0}, vec3{.24f, .8f, 0} + vec3{cosf(i * PI / 3), sinf(i * PI / 3), 0} * .19f, .012f, .012f, 4, false);
        for (float s : {-1.f, 1.f}) m.cyl({.24f, .8f, s * .11f}, {.46f, 1.7f, s * .08f}, .026f, .026f, 7), m.cyl({.24f, .8f, s * .11f}, {.1f, 1.35f, s * .1f}, .026f, .026f, 7);
        lumpSolid(X, {-.6f, 0, -.4f}, {.6f, 2.2f, .4f}, SF_WOOD);
        lumpSolid(X, {.6f, 1.2f, -.14f}, {1.75f, 2.45f, .14f}, SF_WOOD);  // the wheel in the air
        lumpSolid(X, {-.95f, 0, -.58f}, {.95f, .2f, .58f}, SF_CONCRETE);
        break;
      }
      case OD_PANDAS: {
        slabRock(m, .8f, .85f, .28f, 0x8a8478, 41);
        c.grain = .1f, c.tone = .95f;
        const vec3 orange = rgb(0x94602e), black = rgb(0x1c1a1a);
        for (int i = 0; i < 2; i++) {
          const float s = i ? 1.f : -1.f, k = i ? 1.f : .86f;
          const vec3 o{.05f, .26f, s * .27f};
          auto P = [&](float x, float y, float z) { return o + vec3{x, y, z * s} * k; };  // z: away from the other one
          auto R = [&](float x, float y, float z) { return vec3{x, y, z} * k; };
          c.k = .06f;
          c.ink = orange;
          c.ball(P(0, .36f, 0), R(.27f, .35f, .27f));
          c.ink = black;
          c.ball(P(-.02f, .62f, 0), R(.24f, .13f, .26f));
          c.limb({P(.02f, .64f, .22f), P(.25f, .5f, .22f), P(.32f, .55f, -.12f)}, {.1f * k, .09f * k, .08f * k});  // round the other's belly
          c.limb({P(.02f, .64f, -.18f), P(-.02f, .66f, -.4f)}, {.1f * k, .1f * k});
          c.limb({P(.08f, .14f, .16f), P(.38f, .1f, .22f)}, {.13f * k, .11f * k}).ball(P(.44f, .15f, .22f), R(.06f, .12f, .1f));
          c.limb({P(.08f, .14f, -.1f), P(.36f, .1f, -.06f)}, {.12f * k, .1f * k}).ball(P(.42f, .15f, -.06f), R(.06f, .11f, .09f));
          c.k = .03f;
          c.ink = orange;
          const float t = -.07f;  // heads lean together
          c.ball(P(.06f, .97f, t), R(.27f, .25f, .29f)).ball(P(.28f, .89f, t), R(.12f, .1f, .13f));
          c.ink = black;
          c.ball(P(-.02f, 1.19f, t + .22f), R(.05f, .1f, .1f)).ball(P(-.02f, 1.2f, t - .2f), R(.05f, .1f, .1f));
        }
        c.skin(m, .034f, V);
        for (int i = 0; i < 2; i++) {
          const float s = i ? 1.f : -1.f, k = i ? 1.f : .86f;
          const vec3 o{.05f, .26f, s * .27f};
          for (float e : {-1.f, 1.f}) {
            const vec3 p = o + vec3{.275f, 1.0f, s * -.07f + e * .115f} * k;
            m.X = X * mTrans(p) * mQuat(qmul(qaxis({0, 1, 0}, -e * .42f), qaxis({1, 0, 0}, e * .5f)));
            m.st = S(0x1c1a1a, M_PLAIN, .4f);
            m.ball({0, 0, 0}, {.035f, .085f * k, .06f * k}, 12, 7);
          }
          m.X = X;
          m.st = S(0x1c1a1a, M_PLAIN, .25f);
          m.ball(o + vec3{.395f, .925f, s * -.07f} * k, {.035f, .035f, .055f}, 8, 5);
          m.box(o + vec3{.385f, .845f, s * -.07f} * k, {.02f, .006f, .05f});
        }
        for (int i = 0; i < 5; i++) {  // bamboo and one maple behind them
          const float z = -.62f + i * .3f, h = 1.75f - .16f * abs(i - 2);
          const bool maple = i == 3;
          m.st = S(maple ? OAK_DARK : 0x86683e, M_PLAIN, .45f);
          vec3 p{-.35f, .2f, z};
          for (int j = 0; j < 6; j++) {
            const vec3 q{-.35f + .06f * sinf(j * 1.3f + i), .2f + h * (j + 1) / 6, z + .07f * sinf(j * .9f + i * 2)};
            m.cyl(p, q, maple ? .065f : .042f, maple ? .06f : .042f, 7, false);
            if (!maple) hoop(m, q, q - p, .042f, .01f, 8, 4);
            p = q;
          }
          m.st = S(maple ? 0x6e3e22 : 0x6a5a34, M_PLAIN, .6f);
          for (int j = 0; j < 4; j++) {
            const float a = j * 1.7f + i;
            const vec3 al = norm(vec3{cosf(a), maple ? .1f : -.35f, sinf(a)});
            steelLeaf(m, p - vec3{0, j * .12f, 0}, al, norm(cross(al, vec3{0, 1, .1f})), maple ? .28f : .3f, maple ? 1 : 2);
          }
        }
        lumpSolid(X, {-.5f, 0, -.65f}, {.45f, 1.6f, .7f}, SF_WOOD);
        lumpSolid(X, {-.75f, 0, -.8f}, {.75f, .28f, .8f}, SF_CONCRETE);
        break;
      }
      case OD_MOOSE: {
        m.st = S(0x84512f, M_PLAIN, .45f);
        m.cyl({0, -.3f, 0}, {0, .25f, 0}, .5f, .42f, 18, false), m.cyl({0, .25f, 0}, {0, 2.95f, 0}, .42f, .38f, 18, false);
        c.k = .1f;
        c.ink = rgb(0x683f24);
        c.bone({0, 2.8f, 0}, {.06f, 3.35f, 0}, .39f, .31f);
        c.ink = rgb(0x4a2e20);
        c.bone({.06f, 3.35f, 0}, {.22f, 3.78f, 0}, .3f, .2f);
        c.k = .06f;
        c.bone({.2f, 3.84f, 0}, {.72f, 3.66f, 0}, .19f, .125f).ball({.84f, 3.6f, 0}, {.17f, .145f, .14f}).bone({.8f, 3.5f, 0}, {.6f, 3.52f, 0}, .08f, .09f);  // the long nose hangs over
        c.bone({.34f, 3.55f, 0}, {.42f, 3.2f, 0}, .08f, .04f);  // bell
        for (float s : {-1.f, 1.f}) c.bone({.1f, 3.94f, s * .16f}, {-.02f, 4.0f, s * .36f}, .07f, .035f);
        c.ink = rgb(0x5e3a26);
        c.k = .04f;
        for (float s : {-1.f, 1.f}) {
          c.limb({{.18f, 3.98f, s * .1f}, {.16f, 4.05f, s * .34f}}, {.06f, .06f});
          c.ball({.08f, 4.17f, s * .62f}, {.2f, .055f, .34f}, norm(vec3{.45f, .9f, 0}));
        }
        c.skin(m, .038f, V);
        m.st = S(0x6c442c, M_PLAIN, .4f);
        for (float s : {-1.f, 1.f}) {
          for (int i = 0; i < 7; i++) {  // points round the edge of the shovel
            const float a = -.25f + i * .32f;
            const vec3 p{.14f + .06f * sinf(a), 4.2f + .13f * sinf(a), s * (.62f + .27f * cosf(a))}, d{.12f, .2f * sinf(a) + .1f, s * .2f * cosf(a)};
            m.cyl(p, p + d * .6f, .036f, .026f, 6, false), m.cyl(p + d * .6f, p + d + vec3{0, .07f, 0}, .026f, .004f, 6, false);
          }
          for (int i = 0; i < 2; i++) m.cyl({.18f, 4.05f, s * (.3f + i * .1f)}, {.42f, 4.2f + i * .05f, s * (.32f + i * .14f)}, .034f, .005f, 6, false);
        }
        eyes(m, {.33f, 3.9f, .165f}, .03f);
        for (float s : {-1.f, 1.f}) m.ball({.985f, 3.62f, s * .06f}, {.02f, .025f, .022f}, 7, 4);
        m.st = S(0xc8a04a, M_METAL, .4f, 0, .5f);
        m.bbox({.36f, 1.82f, -.24f}, {.44f, 2.18f, .24f});
        m.st = S(0x4a3420, M_PLAIN, .6f);
        for (int i = 0; i < 3; i++) m.box({.442f, 2.08f - i * .09f, 0}, {.004f, .02f, .17f - i * .03f});
        lumpSolid(X, {-.36f, 0, -.36f}, {.36f, 3.6f, .36f}, SF_WOOD);
        break;
      }
      case OD_RHINO: {
        c.k = .22f;
        c.grain = 0, c.tone = 1;
        c.ink = rgb(0xa6abad);
        c.ball({-.3f, 1.05f, 0}, {1.12f, .52f, .58f}).ball({.55f, 1.2f, 0}, {.55f, .48f, .5f}).ball({-1.05f, 1.1f, 0}, {.56f, .54f, .54f});
        c.bone({.75f, 1.15f, 0}, {1.22f, .92f, 0}, .42f, .29f);
        c.k = .1f;
        c.bone({1.2f, .92f, 0}, {1.68f, .62f, 0}, .29f, .22f).ball({1.78f, .52f, 0}, {.19f, .19f, .24f});
        for (float s : {-1.f, 1.f}) {
          c.limb({{.66f, .85f, s * .33f}, {.7f, .45f, s * .34f}, {.66f, .1f, s * .34f}}, {.25f, .17f, .165f}).ball({.7f, .07f, s * .34f}, {.21f, .09f, .19f});
          c.limb({{-1.1f, .9f, s * .32f}, {-1.0f, .5f, s * .35f}, {-1.14f, .1f, s * .35f}}, {.3f, .18f, .16f}).ball({-1.1f, .07f, s * .35f}, {.21f, .09f, .19f});
          c.k = .03f;
          c.bone({1.2f, 1.2f, s * .17f}, {1.18f, 1.52f, s * .27f}, .09f, .045f);
          c.k = .1f;
        }
        c.k = .05f;
        c.limb({{-1.56f, 1.25f, 0}, {-1.7f, 1.0f, 0}, {-1.68f, .72f, 0}}, {.05f, .035f, .05f});
        const Finish A = S(0x9ca1a4, M_METAL, .5f, 0, .6f);
        c.skin(m, .05f, A);
        // strips of sheet: a raised lap and rivets every 30 cm round the body, found by walking in from outside
        for (int i = 0; i < 9; i++) {
          const float x = -1.4f + i * .3f;
          const int n = 26;
          vec3 was{}, wn{};
          for (int j = 0; j <= n; j++) {
            const float a = TAU * j / n;
            const vec3 d{0, sinf(a), cosf(a)}, mid{x, 1.08f, 0};
            float t = 1.1f;
            for (int q = 0; q < 14; q++) t -= c.at(mid + d * t) * .9f;
            const vec3 p = mid + d * t;
            const float e = .02f, z = c.at(p);
            const vec3 nn = norm(vec3{c.at(p + vec3{e, 0, 0}) - z, c.at(p + vec3{0, e, 0}) - z, c.at(p + vec3{0, 0, e}) - z}), q = p + nn * .007f;
            const bool leg = p.y < .62f;
            if (j && !leg && was.y > .62f) {
              m.st = S(0x7c8082, M_METAL, .5f, 0, .35f);
              const vec3 w{.022f, 0, 0};
              const uint32_t b = m.vert(was - w, wn, {0, 0});
              m.vert(was + w, wn, {0, 0}), m.vert(q + w, nn, {0, 0}), m.vert(q - w, nn, {0, 0});
              if (dot(cross(w, q - was), nn) > 0)
                m.tri(b, b + 1, b + 2), m.tri(b, b + 2, b + 3);
              else
                m.tri(b, b + 2, b + 1), m.tri(b, b + 3, b + 2);
              m.st = S(0x5e6466, M_METAL, .4f, 0, .5f);
              for (float s : {-.055f, .055f}) m.ball(q + vec3{s, 0, 0}, {.014f, .014f, .014f}, 5, 3);
            }
            was = q, wn = nn;
          }
        }
        m.st = S(0xc8ccce, M_METAL, .35f, 0, .6f);  // the horn is newer than the rest
        static const vec3 hp[] = {{1.76f, .62f, 0}, {1.88f, .85f, 0}, {1.94f, 1.08f, 0}, {1.92f, 1.32f, 0}};
        static const float hr[] = {.12f, .085f, .05f, .008f};
        for (int i = 0; i < 3; i++) m.cyl(hp[i], hp[i + 1], hr[i], hr[i + 1], 12, false);
        m.cyl({1.52f, .85f, 0}, {1.62f, 1.13f, 0}, .085f, .01f, 12, false);
        eyes(m, {1.42f, .9f, .232f}, .042f);
        for (float s : {-1.f, 1.f}) m.ball({1.93f, .56f, s * .1f}, {.03f, .035f, .025f}, 7, 4);
        lumpSolid(X, {-1.55f, 0, -.52f}, {1.2f, 1.6f, .52f}, SF_METAL);
        lumpSolid(X, {1.2f, 0, -.24f}, {1.9f, 1.0f, .24f}, SF_METAL);
        break;
      }
      case OD_SEALION: {
        slabRock(m, 1.05f, .6f, .3f, 0xa8a49a, 51);
        c.grain = .08f, c.tone = 1;
        c.k = .1f;
        c.ink = rgb(0x4a4c50);
        c.limb({{-.82f, .4f, 0}, {-.5f, .47f, 0}, {-.1f, .55f, 0}, {.16f, .82f, 0}, {.22f, 1.12f, 0}}, {.1f, .2f, .28f, .23f, .15f});
        c.k = .05f;
        c.ball({.27f, 1.24f, 0}, {.15f, .115f, .115f}, {.8f, .6f, 0}).bone({.33f, 1.28f, 0}, {.44f, 1.38f, 0}, .075f, .05f);  // nose up
        c.ink = rgb(0x35373b);
        for (float s : {-1.f, 1.f}) {
          c.limb({{.08f, .62f, s * .2f}, {.12f, .42f, s * .38f}, {.02f, .33f, s * .6f}}, {.1f, .075f, .05f}).ball({.0f, .33f, s * .5f}, {.17f, .04f, .16f});
          c.limb({{-.82f, .4f, s * .04f}, {-1.0f, .36f, s * .12f}, {-1.14f, .38f, s * .24f}}, {.08f, .06f, .05f});
          c.ball({.2f, 1.27f, s * .115f}, {.03f, .015f, .015f});
        }
        c.skin(m, .032f, S(0xffffff, M_PLAIN, .25f));
        eyes(m, {.335f, 1.31f, .075f}, .021f);
        m.ball({.485f, 1.42f, 0}, {.022f, .022f, .028f}, 8, 5);
        m.st = S(0xd8d4c8, M_PLAIN, .5f);
        for (float s : {-1.f, 1.f})
          for (int i = 0; i < 3; i++) m.cyl({.43f, 1.365f, s * .04f}, {.45f - i * .03f, 1.33f - i * .03f, s * .19f}, .005f, .002f, 3, false);
        lumpSolid(X, {-1, 0, -.55f}, {1, .3f, .55f}, SF_CONCRETE);
        lumpSolid(X, {-.7f, 0, -.28f}, {.42f, 1.25f, .28f}, SF_CONCRETE);
        break;
      }
      case OD_WHITEOAK:
        steelTree(m, 0xe4e6e6, 4.6f, .2f, 0, .8f, 9, 3);
        lumpSolid(X, {-.2f, 0, -.2f}, {.2f, 4, .2f}, SF_METAL);
        break;
      case OD_RED:
      case OD_GREEN:
      case OD_YELLOW: {
        const int i = o.kind - OD_RED;
        steelTree(m, i == 0 ? 0xc0202c : i == 1 ? 0x1f5a48 : 0xe8c84a, 4.6f, .085f, i == 0 ? 1 : i == 1 ? 2 : 3, i == 2 ? .42f : .78f, i ? 9 : 7, 11 + i);
        lumpSolid(X, {-.09f, 0, -.09f}, {.09f, 4, .09f}, SF_METAL);
        break;
      }
      case OD_BIKEROOF: {
        const mat4 Y = X * mAt({0, 0, 0}, PI / 2);  // its open side, -z, looks where the front does; x along the roof
        const Mark from = mark();
        townShelter(false);  // built at the origin, as for the props
        for (size_t i = from.v; i < mesh.v.size(); i++) mesh.v[i].p = xform(Y, mesh.v[i].p), mesh.v[i].n = xdir(Y, mesh.v[i].n);
        for (size_t i = from.g; i < glass.v.size(); i++) glass.v[i].p = xform(Y, glass.v[i].p), glass.v[i].n = xdir(Y, glass.v[i].n);
        for (size_t i = from.s; i < sol.size(); i++) {
          Solid &q = sol[i];
          const vec3 c = xform(Y, {q.cx, 0, q.cz});
          q.cx = c.x, q.cz = c.z, q.cs = Y.m[0], q.sn = Y.m[2];
          q.y0 += CURB, q.ya += CURB, q.yb += CURB;
        }
        m.X = Y * mTrans({0, 2.55f, 0});
        m.st = S(0x1d1c20, M_PLAIN, .4f);
        std::vector<vec3> a;
        for (int i = 0; i <= 8; i++) a.push_back({-1.5f + i * .375f, .22f - .22f * (i - 4) * (i - 4) / 16.f, 0});
        m.tube(a, .035f, 6);
        m.cyl({0, 0, 0}, {0, .22f, 0}, .03f, .03f, 6);
        const float R = .65f, y = .2f + R, w = .76f;
        for (float s : {-1.f, 1.f}) hoop(m, {s * w, y, 0}, {0, 0, 1}, R - .035f, .035f, 34, 6);
        m.box({0, y, 0}, {w + R - .03f, .03f, .03f});
        a.clear();  // one tube from hub to hub over the top, as a child draws it
        const float t = y + R + .22f;
        a = {{-.46f, y + R - .06f, 0}, {-.42f, y + R + .08f, 0}, {-.33f, t - .03f, 0}, {-.2f, t, 0}, {.36f, t, 0}, {.49f, t - .03f, 0}, {.56f, y + R + .08f, 0}, {.56f, y + R - .03f, 0}};
        m.tube(a, .035f, 6);
        m.cyl({-.2f, t, 0}, {-.2f, t + .1f, 0}, .025f, .025f, 6);
        m.ball({-.2f, t + .12f, 0}, {.22f, .035f, .08f}, 12, 6);
        a = {{.44f, t, 0}, {.4f, t + .14f, 0}, {.56f, t + .22f, 0}, {.7f, t + .2f, 0}, {.74f, t + .1f, 0}, {.64f, t + .04f, 0}};
        m.tube(a, .03f, 6);
        break;
      }
    }
  }
  void oddGrove(const Odd &o) {  // blue ones among tubs of flowers, on ground painted lime
    static const vec2 at[] = {{-6.6f, -3.2f}, {-6, 2.6f}, {-3.4f, -.4f}, {-2.2f, 4}, {-1, -3.8f}, {.8f, 1}, {2.6f, -2.6f}, {3.4f, 3.9f}, {5.6f, -.6f}, {7, 2.8f}};
    const mat4 F = mAt({o.x, CURB, o.z}, -20 * PI / 180);  // away from the road
    const Mark g = mark();
    MB m = mb();
    m.X = F;
    m.st = S(0xc1d46a, M_PLAIN, .9f);
    const float a = 8, b = 5, k = 1.6f;
    m.quad({-a + k, .012f, b}, {a, .012f, b}, {a, .012f, -b + k}, {-a + k, .012f, -b + k});
    m.quad({-a, .012f, b - k}, {-a + k, .012f, b}, {-a + k, .012f, -b}, {-a, .012f, -b});
    m.quad({-a + k, .012f, -b + k}, {a, .012f, -b + k}, {a - k, .012f, -b}, {-a + k, .012f, -b});
    drape(g);
    for (int i = 0; i < 10; i++) {
      const Mark s = mark();
      const vec3 p = xform(F, {at[i].x, 0, at[i].y});
      const mat4 X = mAt(p, i * 1.9f);
      MB t = mb();
      t.X = X;
      steelTree(t, 0x2f4a92, 3.7f + (i * 7 % 5) * .17f, .075f, i % 4, i % 4 == 3 ? .34f : .56f, 7, 40 + i);
      lumpSolid(X, {-.08f, 0, -.08f}, {.08f, 3.4f, .08f}, SF_METAL);
      raise(s, gTown.lift(p.x, p.z));
    }
    static const vec2 tub[] = {{-7.2f, -.4f}, {-3.8f, -3.4f}, {-3.6f, 2.8f}, {2, -4.4f}, {3.4f, .8f}, {7.2f, -3.2f}};
    for (vec2 q : tub) {
      const Mark s = mark();
      const vec3 p = xform(F, {q.x, 0, q.y});
      MB t = mb();
      t.X = mAt(p);
      t.st = S(0xd9d9d6, M_PLAIN, .6f);
      t.cyl({0, -.2f, 0}, {0, .72f, 0}, .34f, .52f, 18, false), t.cyl({0, .72f, 0}, {0, .82f, 0}, .58f, .58f, 18);
      t.st = S(0x3a2c20, M_PLAIN, .9f);
      t.cyl({0, .82f, 0}, {0, .826f, 0}, .5f, .5f, 14);
      Rng r((int)(q.x * 10) + 99);
      for (int i = 0; i < 16; i++) {
        const float n = r.r(0, TAU), k = r.r(0, .4f);
        const bool tall = k < .2f;
        t.st = S(tall ? 0x8ab03a : i % 3 ? 0x8a3a7a : 0x4a7a34, M_PLAIN, .8f);
        const vec3 c{k * cosf(n), .8f, k * sinf(n)}, al = norm(vec3{cosf(n) * .5f, 1, sinf(n) * .5f});
        if (tall)
          steelLeaf(t, c, al, norm(cross(al, vec3{sinf(n), 0, -cosf(n)})), .5f, 2);
        else
          t.ball(c, {.13f, .1f, .13f}, 6, 4);
      }
      solid(SOL_CYL, p, {.56f, 0, .56f}, 0, CURB, CURB + .82f, CURB + .82f, SF_CONCRETE);
      raise(s, gTown.lift(p.x, p.z));
    }
  }
  void beaverFoot(vec3 a, vec3 b) {  // the stone it stands on, along the ground from a to b: low enough to ride over once the iron is down
    MB m = mb();
    const vec3 c = (a + b) * .5f, d = b - a;
    const float h = len(flat(d)) * .5f, yaw = atan2f(d.z, d.x), rise = d.y * .5f;
    m.X = mAt(c, yaw);
    m.X.m[1] = rise / h;
    m.st = S(0xc8c4bc, M_STONE, .85f, 0, 1);
    m.bbox({-h, -.4f, -.16f}, {h, .2f, .16f}, 4);
    solid(SOL_WEDGE, {c.x, 0, c.z}, {h, 0, .16f}, yaw + (rise < 0 ? PI : 0), c.y - fabsf(rise) - .4f, c.y - fabsf(rise) + .2f, c.y + fabsf(rise) + .201f, SF_CONCRETE);
  }
  void beaverPanel(float h) {  // h to each side along x
    MB m = mb();
    const float y = .82f;
    m.st = S(0x24262c, M_PLAIN, .45f);
    m.bbox({-h, 1.36f, -.035f}, {h, 1.41f, .035f});
    for (float s : {-1.f, 1.f}) {
      m.bbox({s * h - .03f, .14f, -.03f}, {s * h + .03f, 1.37f, .03f}, 12);  // at both ends: the next panel has its own in the same place
      m.cyl({s * h, y, 0}, {s * .42f, y, 0}, .025f, .025f, 6, false);
      m.ball({s * .44f, y, 0}, {.06f, .045f, .045f}, 7, 5);
      m.cyl({s * .37f, y, 0}, {s * .23f, y, 0}, .035f, .035f, 5, false);
      m.cyl({0, y + s * .23f, 0}, {0, s > 0 ? 1.37f : .15f, 0}, .04f, .045f, 5, false);
    }
    hoop(m, {0, y, 0}, {0, 0, 1}, .36f, .035f, 20, 5);
    hoop(m, {0, y, 0}, {0, 0, 1}, .225f, .028f, 16, 5);
    m.ball({.03f, y + .01f, 0}, {.14f, .1f, .055f}, 10, 6);  // hunched, nose to the left, tail under him
    m.ball({-.1f, y - .025f, 0}, {.08f, .06f, .05f}, 9, 5);
    m.ball({-.155f, y - .04f, 0}, {.035f, .03f, .03f}, 6, 4);
    m.ball({-.06f, y + .035f, 0}, {.018f, .018f, .055f}, 5, 3);
    m.ball({.04f, y - .085f, 0}, {.14f, .022f, .05f}, 8, 4);
    solid(SOL_BOX, {0, 0, 0}, {h, 0, .06f}, 0, .2f, 1.41f, 1.41f, SF_METAL, true);
  }
  void townOdds(const TownTile &t, bool fine) {
    if (!fine || gTown.file != "london-on") return;  // nothing of it is seen from the next tile but one
    auto mine = [&](float x, float z) { return x >= t.x0 && z >= t.z0 && x < t.x0 + Town::T && z < t.z0 + Town::T; };
    for (auto &o : odds()) {
      if (!mine(o.x, o.z)) continue;
      if (o.kind == OD_GROVE) {
        oddGrove(o);
        continue;
      }
      const Mark from = mark();
      oddOne(o, mAt({o.x, CURB, o.z}, o.yaw()));
      raise(from, gTown.lift(o.x, o.z));
    }
    for (vec4 r : beaverFence()) {
      const vec2 a{r.x, r.y}, d = vec2{r.z, r.w} - a;
      const int n = std::max(1, (int)lroundf(len(d) / 2.4f));
      for (int i = 0; i < n; i++) {
        const vec2 p = a + d * ((i + .5f) / n), u = a + d * ((float)i / n), v = a + d * ((i + 1.f) / n);
        if (!mine(p.x, p.y)) continue;
        const float yu = gTown.lift(u.x, u.y), yv = gTown.lift(v.x, v.y);
        beaverFoot({u.x, CURB + yu, u.y}, {v.x, CURB + yv, v.y});
        prop(PR_BEAVER, {p.x, CURB + (yu + yv) * .5f - gTown.lift(p.x, p.y), p.y}, atan2f(d.y, d.x));  // townTile() adds what lies under it
        props.back().size.x = len(d) / n * .5f / PROPS[PR_BEAVER].r;
        props.back().lean.x = (yv - yu) * .5f;
      }
    }
  }
