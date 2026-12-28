// ============================================================================
//  21. CITY PLAN
//      One drawing of the whole city as soft-edged polygons, built once from
//      gMap, turned and scaled on the GPU. The radar is a round window onto it,
//      the big map the same drawing with names, a legend and a pin.
// ============================================================================
#include <future>

static const char *VS_PLAN = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aN; layout(location=2) in vec3 aW; layout(location=3) in vec4 aC; uniform vec2 uX,uY,uO,uScr; uniform float uPpm; out vec4 vC;
void main(){ vec2 q=aP+aN*(max(aW.x,aW.y/uPpm)+(aW.z-.5)/uPpm),s=vec2(dot(uX,q),dot(uY,q))+uO; vC=vec4(aC.rgb,aC.a*(1.-aW.z)); gl_Position=vec4(s.x/uScr.x*2.-1.,1.-s.y/uScr.y*2.,0.,1.); }
)GLSL";
static const char *FS_PLAN = R"GLSL(
in vec4 vC; out vec4 o; uniform vec3 uRound; void main(){ o=vC; if(uRound.z>0.) o.a*=clamp(uRound.z-distance(gl_FragCoord.xy,uRound.xy)+.5,0.,1.); }
)GLSL";

struct Chart;
static void busUnder(const Chart &c);  // bus_page.h: the lines under the names, the panels over them, ENTER, whether it shows
static void busOver(const Chart &c);
static bool busPress(const Chart &c);
static bool busShown();
static bool forSale();  // homes.h: the house under the cursor has to be bought first
static bool busCan();
static void busToggle();
struct Chart {
  struct V {
    float x, z, nx, nz, w, least, out;
    uint8_t c[4];
  };  // the corner moves along n by w metres, by `least` pixels at the least, and half a pixel in or out for the soft edge
  static constexpr unsigned WATER = 0x16384a, ROAD = 0x9b958d, WALK = 0x4b4850, LAND = 0x46444b, GREEN = 0x3c6334, SAND = 0x7d6c4a, WAY = 0xfbb51c,
                            HOT = 0xd9b98a, PATH = 0x72efda;
  std::vector<V> vb;
  GLuint vao = 0, vbo = 0, rao = 0, rbo = 0;
  GLsizei n = 0, rn = 0;
  Prog prog;
  struct Part {
    vec2 c;
    float r;
    GLint first;
    GLsizei n;
  };
  std::vector<Part> part;
  struct PathName {
    const Town::Path *path;
    vec2 at;
    float rot, length;
  };
  struct PathSquare {
    int piece = -1;
    std::vector<PathName> names;
  };
  std::vector<PathSquare> squares;
  size_t firstPath = 0, pastPaths = 0;
  static constexpr float PATH_ZOOM = .14f;
  template <class F> void pathSquares(vec2 at, float hx, float hz, F visit) const {
    if (squares.empty() || hidden(PATHS)) return;
    for (int b = gTown.iz(at.y - hz) / 4; b <= gTown.iz(at.y + hz) / 4; b++)
      for (int a = gTown.ix(at.x - hx) / 4; a <= gTown.ix(at.x + hx) / 4; a++)
        visit(squares[b * ((gTown.nx + 3) / 4) + a]);
  }
  std::vector<GLint> from;
  std::vector<GLsizei> many;
  struct Mark {
    const char *name;
    vec2 p;
    int tier;
  };
  std::vector<Mark> marks;
  std::vector<Blip> fixed;  // names on the big map; places that are always on it

  // ---- drawing it ----
  void put(vec2 p, vec2 q, float w, float least, float out, vec4 c) {
    V v{p.x, p.y, q.x, q.y, w, least, out, {Ink::b8(c.x), Ink::b8(c.y), Ink::b8(c.z), Ink::b8(c.w)}};
    vb.push_back(v);
  }
  void fill(const Poly &q, vec4 c) {
    const size_t N = q.size();
    if (N < 3) return;
    float s = polyArea(q) > 0 ? 1.f : -1.f;
    std::vector<vec2> u(N);
    vec2 m{0, 0};
    for (size_t i = 0; i < N; i++) {
      m = m + q[i] * (1.f / N);
      vec2 a = norm(q[i] - q[(i + N - 1) % N]), b = norm(q[(i + 1) % N] - q[i]), k = norm(vec2{a.y + b.y, -a.x - b.x} * s);
      u[i] = k * (1 / std::max(.4f, dot(k, vec2{b.y, -b.x} * s)));
    }
    for (size_t i = 0; i < N; i++) {
      size_t j = (i + 1) % N;
      put(m, {0, 0}, 0, 0, 0, c);
      put(q[i], u[i], 0, 0, 0, c);
      put(q[j], u[j], 0, 0, 0, c);
      for (int k : {0, 1, 2, 0, 2, 3}) {
        bool a = k == 0 || k == 3;
        put(q[a ? i : j], u[a ? i : j], 0, 0, k > 1 ? 1.f : 0.f, c);
      }
    }
  }
  void rect(float x0, float z0, float x1, float z1, vec4 c) { fill({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, c); }
  void disc(float x, float z, float r, vec4 c, float ry = -1) {
    Poly q;
    for (int i = 0; i < 28; i++) q.push_back({x + r * cosf(TAU * i / 28), z + (ry > 0 ? ry : r) * sinf(TAU * i / 28)});
    fill(q, c);
  }
  void band(const std::vector<vec2> &p, float hw, float least, vec4 c) {
    const size_t N = p.size();
    if (N < 2) return;
    std::vector<vec2> u(N);
    for (size_t i = 0; i < N; i++) {
      vec2 a = norm(p[std::max<size_t>(i, 1)] - p[std::max<size_t>(i, 1) - 1]), b = norm(p[std::min(i + 1, N - 1)] - p[std::min(i + 1, N - 1) - 1]),
           k = norm(vec2{-a.y - b.y, a.x + b.x});
      u[i] = k * (1 / std::max(.5f, dot(k, vec2{-b.y, b.x})));
    }
    for (size_t i = 0; i + 1 < N; i++) {
      vec2 a = p[i], b = p[i + 1], ua = u[i], ub = u[i + 1];
      put(a, ua, hw, least, 0, c);
      put(b, ub, hw, least, 0, c);
      put(b, ub * -1.f, hw, least, 0, c);
      put(a, ua, hw, least, 0, c);
      put(b, ub * -1.f, hw, least, 0, c);
      put(a, ua * -1.f, hw, least, 0, c);
      for (float s : {1.f, -1.f})
        for (int k : {0, 1, 2, 0, 2, 3}) {
          bool e = k == 0 || k == 3;
          put(e ? a : b, (e ? ua : ub) * s, hw, least, k > 1 ? 1.f : 0.f, c);
        }
    }
  }
  static std::vector<vec2> flatten(const std::vector<vec3> &p, float ext = 0) {
    std::vector<vec2> o;
    for (vec3 v : p)
      if (o.empty() || len(vec2{v.x, v.z} - o.back()) > .5f) o.push_back({v.x, v.z});
    if (ext > 0 && o.size() > 1) {
      o.front() = o.front() - norm(o[1] - o[0]) * ext;
      size_t k = o.size() - 1;
      o[k] = o[k] + norm(o[k] - o[k - 1]) * ext;
    }
    return o;
  }

  void buildPaths(int nx, int nz, float K) {
    if (gTown.paths.empty()) return;
    struct Stroke {
      int kind;
      std::vector<vec2> p;
    };
    squares.resize(nx * nz);
    std::vector<std::vector<Stroke>> lines(nx * nz);
    auto cell = [&](vec2 p) { return gTown.iz(p.y) / 4 * nx + gTown.ix(p.x) / 4; };
    for (auto &path : gTown.paths) {
      const auto &p = path.p;
      float L = 0;
      for (size_t i = 1; i < p.size(); i++) L += len(p[i] - p[i - 1]);
      if (L <= 0) continue;
      const float step = L / ceilf(L / 70);
      float next = step * .5f, at = 0;
      int last = -1;
      for (size_t i = 1; i < p.size(); i++) {
        const vec2 a = p[i - 1], d = p[i] - a;
        const float l = len(d);
        if (l <= 0) continue;
        if (!path.name.empty()) {
          const float rot = atan2f(d.y, d.x);
          for (; next < at + l; next += step) {
            const vec2 m = a + d * ((next - at) / l);
            squares[cell(m)].names.push_back({&path, m, rot, L});
          }
        }
        // Keep the dash spacing through bends. No stroke reaches over 128 m beyond its square.
        for (float s = 0; s < l;) {
          const float phase = fmodf(at + s, 24);
          const bool gap = path.kind == 2 && phase >= 15;
          const float end = std::min(l, s + (path.kind == 2 ? (gap ? 24 : 15) - phase : 256));
          if (gap) last = -1;
          else {
            const vec2 u = a + d * (s / l), v = a + d * (end / l);
            const int j = cell((u + v) * .5f);
            if (j != last) lines[j].push_back({path.kind, {u}});
            lines[j].back().p.push_back(v);
            last = j;
          }
          s = end;
        }
        at += l;
      }
    }
    firstPath = part.size();
    for (int j = 0; j < nx * nz; j++) {
      if (lines[j].empty()) continue;
      squares[j].piece = (int)part.size();
      for (auto &s : lines[j]) band(s.p, s.kind == 0 ? 1.05f : .85f, .30f, Ink::C(PATH));
      cut({gTown.x0 + (j % nx + .5f) * K, gTown.z0 + (j / nx + .5f) * K}, K);
    }
    pastPaths = part.size();
  }

  // City packs: water and green from the ground itself, roads by rank, in squares of a kilometre so that only what shows is drawn.
  void buildTown() {
    auto C = [](unsigned h, float a = 1) { return Ink::C(h, a); };
    auto quad = [&](float x0, float z0, float x1, float z1, vec4 c) {
      for (vec2 q : {vec2{x0, z0}, vec2{x1, z0}, vec2{x1, z1}, vec2{x0, z0}, vec2{x1, z1}, vec2{x0, z1}}) put(q, {0, 0}, 0, 0, 0, c);
    };
    quad(gTown.x0 - 9000, gTown.z0 - 9000, gTown.x1 + 9000, gTown.z1 + 9000, C(0x2c3d37));
    quad(gTown.x0, gTown.z0, gTown.x1, gTown.z1, C(LAND));
    cut({0, 0}, 1e9f);
    const float K = 1024;
    const int nx = (int)ceilf((gTown.x1 - gTown.x0) / K), nz = (int)ceilf((gTown.z1 - gTown.z0) / K);
    auto close = [&](int a, int b) { cut({gTown.x0 + (a + .5f) * K, gTown.z0 + (b + .5f) * K}, K); };
    const int W_ = gTown.nx * 32, H_ = gTown.nz * 32, n = (int)K / 8;
    auto tint = [&](TownClass k) -> unsigned {
      switch (k) {
        case TC_WOOD: return 0x34552e;
        case TC_GRASS: return 0x46573c;
        case TC_PITCH: return 0x4c7a40;
        case TC_FARM: return 0x5e5a40;
        case TC_PAVED: return 0x47564f;
        case TC_LOT: return 0x51615a;
        default: return 0;
      }
    };
    for (int b = 0; b < nz; b++)
      for (int a = 0; a < nx; a++) {
        for (int j = b * n; j < std::min(H_, (b + 1) * n); j += 2)
          for (int i = a * n, e; i < std::min(W_, (a + 1) * n); i = e) {
            const unsigned c = tint((TownClass)gTown.over[(size_t)j * W_ + i]);
            for (e = i + 1; e < std::min(W_, (a + 1) * n) && tint((TownClass)gTown.over[(size_t)j * W_ + e]) == c; e++) {
            }
            if (c) quad(gTown.x0 + i * 8, gTown.z0 + j * 8, gTown.x0 + e * 8, gTown.z0 + j * 8 + 16, C(c));
          }
        close(a, b);
      }
    std::vector<std::vector<vec2>> wet((size_t)gTown.nx * gTown.nz);
    World::parallel((int)wet.size(), [&](int q) {
      const int a = q % gTown.nx, b = q / gTown.nx;
      bool any = false;
      for (int j = 0; j < 32 && !any; j++)
        for (int i = 0; i < 32 && !any; i++) any = gTown.over[(size_t)(b * 32 + j) * W_ + a * 32 + i] == TC_WATER;
      if (!any) return;
      for (auto &l : gTown.get(a, b).layer)
        if (l.k == TC_WATER)
          for (uint32_t i : l.i) wet[q].push_back(l.v[i]);
    });
    for (int b = 0; b < nz; b++)
      for (int a = 0; a < nx; a++) {
        for (int j = b * 4; j < std::min(gTown.nz, b * 4 + 4); j++)
          for (int i = a * 4; i < std::min(gTown.nx, a * 4 + 4); i++)
            for (vec2 q : wet[(size_t)j * gTown.nx + i]) put(q, {0, 0}, 0, 0, 0, C(0x2a6684));
        close(a, b);
      }
    buildPaths(nx, nz, K);
    std::vector<int> by[3];
    for (size_t i = 0; i < gTown.road.size(); i++) by[gTown.road[i].rank < 2 ? 2 : gTown.road[i].rank < 4 ? 1 : 0].push_back((int)i);
    for (int k = 0; k < 3; k++) {
      std::vector<std::vector<int>> in((size_t)nx * nz);
      for (int i : by[k]) {
        const vec3 q = gTown.road[i].p[gTown.road[i].p.size() / 2];
        in[(size_t)std::min(nz - 1, (int)((q.z - gTown.z0) / K)) * nx + std::min(nx - 1, (int)((q.x - gTown.x0) / K))].push_back(i);
      }
      for (int b = 0; b < nz; b++)
        for (int a = 0; a < nx; a++) {
          float r = K;
          for (int i : in[(size_t)b * nx + a]) {
            const TownRoad &q = gTown.road[i];
            for (auto &p : q.p) r = std::max(r, len(vec2{p.x, p.z} - vec2{gTown.x0 + (a + .5f) * K, gTown.z0 + (b + .5f) * K}));
            band(flatten(q.p, k ? 2.f : 1.f), q.hw, k == 2 ? 1.3f : k ? .9f : .32f, C(k == 2 ? 0xc89a5a : k ? 0xb4aea4 : ROAD));
          }
          cut({gTown.x0 + (a + .5f) * K, gTown.z0 + (b + .5f) * K}, r);
        }
    }
    for (auto &t : gTown.rail) {  // railways: a dark line with pale dashes, over the streets, where the crossings are
      const std::vector<vec2> p = flatten(t.p, 1);
      band(p, 3.4f, 1.5f, C(0x17161b));
      float at = 0;
      for (size_t i = 1; i < p.size(); i++) {
        const vec2 d = p[i] - p[i - 1];
        const float L = len(d);
        for (float s = std::ceil((at - 13) / 26) * 26; s < at + L; s += 26) {
          const float s0 = std::max(s, at) - at, s1 = std::min(s + 13, at + L) - at;
          if (s1 - s0 > .5f) band({p[i - 1] + d * (s0 / L), p[i - 1] + d * (s1 / L)}, 1.9f, .75f, C(0xe6e0d2));
        }
        at += L;
      }
      cut((t.lo + t.hi) * .5f, len(t.hi - t.lo) * .5f + 6);
    }
  }
  void build() {
    if (gTown.on) return buildTown();
    auto C = [](unsigned h, float a = 1) { return Ink::C(h, a); };
    const float FAR = 4200;
    const vec4 road = C(ROAD), walk = C(WALK), dim = C(0x403e46);
    // the land, with streets in it and blocks laid on top; beyond the edge of play the grid goes on, fainter
    rect(SHORE_W, -FAR, SHORE_E, FAR, C(0x5b5860));
    rect(SHORE_W, stZ(ST_HI) - 6, SHORE_E, stZ(ST_LO) + 6, road);
    rect(SHORE_E + 235, -FAR, FAR, FAR, C(0x3f3d44));
    for (int i = -1; i < AV_N; i++)
      for (int k = 21; k < 86; k++) {
        if (k >= ST_LO && k < ST_HI) continue;
        float x0 = i < 0 ? SHORE_W + 6 : avX(i) + 9, x1 = i + 1 < AV_N ? avX(i + 1) - 9 : SHORE_E - 24;
        if (x0 > x1 || (i >= A8 && i < A5 && k >= 59)) continue;
        rect(x0, stZ(k + 1) + 6, x1, stZ(k) - 6, dim);
      }
    rect(SHORE_W, stZ(ST_HI) - 6, avX(A12) - 13, stZ(ST_LO) + 6, walk);
    rect(avX(A1) + 8, stZ(ST_HI) - 6, EDR_X - EDR_HW, stZ(ST_LO) + 6, C(0x44424a));
    for (int k : {59, 42, 34}) rect(avX(A1), stZ(k) - 9, EDR_X, stZ(k) + 9, road);
    rect(PARK_X0, -FAR, PARK_X1, PARK_Z1, C(GREEN));
    disc(POND.x, POND.y, POND_R, C(WATER));
    {
      static const vec2 lawn[] = {{360, -1000}, {470, -1120}, {600, -1230}, {390, -1260}, {700, -1150}};
      for (vec2 q : lawn) disc(q.x, q.y, 34, C(0x4c7a40), 24);
      std::vector<vec2> w;
      for (int i = 0; i <= 40; i++) {
        float t = i / 40.f;
        w.push_back({lerp(300, 760, t), -950 - 90 * sinf(t * PI * 1.6f) - 60 * t});
      }
      band(w, 2.2f, .8f, C(0x8a8a68));
      w.clear();
      for (int i = 0; i <= 40; i++) {
        float t = i / 40.f;
        w.push_back({420 + 60 * sinf(t * 5), lerp(-935, -1420, t)});
      }
      band(w, 2.2f, .8f, C(0x8a8a68));
      w.clear();
      for (int i = 0; i <= 40; i++) {
        float t = i / 40.f;
        w.push_back({lerp(770, 300, t), -1180 - 60 * sinf(t * 6)});
      }
      band(w, 5, .9f, C(0x9a9484));
    }
    cut({0, 0}, 1e9f);
    // blocks and what stands on them
    std::vector<std::vector<Kit::Lot>> lots(gMap.block.size());
    World::parallel((int)gMap.block.size(), [&](int i) { lots[i] = Kit::plan(gMap.block[i]); });
    for (size_t i = 0; i < gMap.block.size(); i++) {
      const Block &b = gMap.block[i];
      if (b.special == BK_PARK) continue;
      if (b.special != BK_BRYANT)
        for (auto &p : b.pad) fill(p, walk);
      for (auto &l : lots[i]) {
        float k = sat(l.H / 150);
        fill(insetPoly(l.p, [](vec2) { return .5f; }), Ink::lit(C(0x2a2930), 1 + .75f * k));
      }
      if (b.special != BK_CITY && b.special != BK_SKATE) special(b);
      cut({(b.x0 + b.x1) * .5f, (b.z0 + b.z1) * .5f}, 120);
    }
    rect(-80, stZ(47) - 6, 80, stZ(47) + 6, C(0x6d6455));  // the skate block has no traffic
    for (int i = 1; i < 4; i++) {
      vec4 c = C(0x2b5a70, .75f - i * .17f);
      float o = 9.f * i;
      band({{SHORE_W - o, -FAR}, {SHORE_W - o, FAR}}, .7f, .5f, c);
      band({{SHORE_E + o, -FAR}, {SHORE_E + o, FAR}}, .7f, .5f, c);
      band({{SHORE_E + 235 - o, -FAR}, {SHORE_E + 235 - o, FAR}}, .7f, .5f, c);
      band({{NJ_SHORE + o, -FAR},
            {NJ_SHORE + o, YARD_Z0 - o},
            {YARD_X + o, YARD_Z0 - o},
            {YARD_X + o, YARD_Z1 + o},
            {NJ_SHORE + o, YARD_Z1 + o},
            {NJ_SHORE + o, FAR}},
           .7f, .5f, c);
    }  // lines in the water along the banks
    // the shore: piers, the ship, the ferry docks
    struct P {
      float x, z0, z1;
      int k;
    };
    static const P pier[] = {{-606, -902, -866, 1}, {-700, -676, -618, 1}, {-700, -314, -232, 1}, {-556, -140, -124, 0}, {-700, 2, 23, 0},
                             {-650, 168, 214, 2},   {-590, 262, 274, 0},   {-560, 320, 331, 0},   {-520, 414, 424, 0},   {-540, 466, 524, 1},
                             {-630, 618, 676, 0},   {-690, 772, 830, 2},   {-566, 926, 966, 0},   {-600, 1000, 1050, 1}};
    for (auto &p : pier) {
      rect(p.x, p.z0, SHORE_W + 1, p.z1, C(0x5a5650));
      if (p.k == 1) rect(p.x + 6, p.z0 + 5, SHORE_W - 14, p.z1 - 5, C(0x35333a));
      if (p.k == 2) rect(p.x + 8, p.z0 + 6, SHORE_W - 40, p.z1 - 6, C(GREEN));
    }
    fill({{-488, 30}, {-618, 27}, {-690, 37}, {-702, 40}, {-702, 52}, {-690, 56}, {-638, 67}, {-512, 67}, {-488, 61}}, C(0x5c666e));
    for (vec2 h : {vec2{-502, 948}, vec2{-525, 948}, vec2{-548, 948}}) disc(h.x, h.y, 7, C(0x2c2b31));
    // New Jersey: the bank, the cliff, the town, the quarry
    Poly low = {{NJ_TOP - 10, -FAR}, {NJ_SHORE, -FAR}, {NJ_SHORE, FAR}, {NJ_TOP - 10, FAR}};
    fill(low, C(0x4f5146));
    rect(NJ_SHORE - 1, YARD_Z0, YARD_X, YARD_Z1, C(0x5a5650));
    rect(NJ_SHORE, 482, YARD_X - 30, 545, C(0x474349));
    rect(NJ_SHORE, 636, YARD_X - 60, 694, C(0x474349));
    fill({{-1147, 594}, {-1121, 594}, {-1121, 822}, {-1134, 846}, {-1147, 822}}, C(0x6b3a34));
    for (vec4 j : {vec4{-1186, -452, -446, 0}, vec4{-1186, -402, -396, 0}, vec4{-1186, -352, -346, 0}}) rect(NJ_SHORE, j.y, j.x, j.z, C(0x5a5650));
    rect(-1290, -232, -1273, -98, C(0x35333a));
    rect(-1289, -694, -1273, -590, C(0x35333a));
    rect(-1290, 270, -1274, 400, C(0x35333a));
    for (int i = 0; i < 6; i++) disc(-1291, 745 + i * 34.f, 13, C(0x6a6a64));
    std::vector<vec2> edge;
    for (float z = -1700; z <= 1500; z += 12) edge.push_back({brink(z), z});
    for (size_t i = 0; i + 1 < edge.size(); i++) fill({{-FAR, edge[i].y}, edge[i], edge[i + 1], {-FAR, edge[i + 1].y}}, C(LAND));
    rect(-FAR, -FAR, NJ_TOP, -1690, C(LAND));
    rect(-FAR, 1490, NJ_TOP, FAR, C(LAND));
    band(edge, 1.6f, 1.1f, C(0x8c7f6c));
    for (size_t i = 0; i < edge.size(); i++)
      band({edge[i], edge[i] + vec2{11.f + 4 * (i & 1), 0}}, .8f, .5f, C(0x8c7f6c, .8f));  // hachures down the cliff face
    for (int k = -1; k < 10; k++)
      for (int i = 0; i < 4; i++) {
        float x0 = i == 0 ? NJ_TOP - 6 : NJ_AV[i - 1] - 8, x1 = i < 3 ? NJ_AV[i] + 8 : -2100, z0 = k < 0 ? -1240 : NJ_ST[k] + 8,
              z1 = k < 9 ? NJ_ST[k + 1] - 8 : 700;
        if (i == 0 && k == 9) continue;
        if (x0 - x1 < 10) continue;
        rect(x1, z0, x0, z1, C(0x38363d));
        if (i == 1 || i == 2) {
          float x = x1 + 7;
          Rng r(k * 5 + i);
          while (x < x0 - 18) {
            float w = r.r(12, 20);
            for (int s = 0; s < 2; s++) {
              float d = r.r(13, 22), z = s ? z1 - 5 - d : z0 + 5;
              rect(x, z, x + w, z + d, Ink::lit(C(0x2b2a30), r.r(1, 1.3f)));
            }
            x += w + r.r(3, 8);
          }
        }
      }
    rect(PIT_X0, PIT_Z0, PIT_X1, PIT_Z1, C(0x6a5c42));
    rect(PIT_X0 + 18, PIT_Z0 + 18, PIT_X1 - 18, PIT_Z1 - 18, C(SAND));
    {
      std::vector<vec2> t;
      for (size_t i = 0; i < njCourse().p.size(); i += 6) t.push_back({njCourse().p[i].x, njCourse().p[i].z});
      t.push_back(t[0]);
      band(t, 3.4f, 1, C(0x4e4130));
    }
    rect(-1310, -1240, RIVER_RD + 8, -1000, C(0x4f5146));
    // roads over it all, so that none is thinner than a line can be
    for (int pass = 0; pass < 2; pass++)
      for (auto &r : gMap.road) {
        bool high = r.kind == RK_BRIDGE;
        if (high != (pass == 1)) continue;
        auto p = flatten(r.p, high ? 1.f : 4.f);
        float hw = r.kind == RK_JERSEY && r.hw > 12 ? 12.f : r.hw;
        if (high) band(p, hw + 3, 2.4f, C(0x201e25));
        if (r.kind == RK_JERSEY) band(p, hw + 1.8f, 1.1f, C(0x33313a));
      }
    for (int pass = 0; pass < 2; pass++)
      for (auto &r : gMap.road) {
        bool high = r.kind == RK_BRIDGE;
        if (high != (pass == 1)) continue;
        float hw = r.kind == RK_JERSEY && r.hw > 12 ? 12.f : r.hw;
        band(flatten(r.p, high ? 1.f : 4.f), hw,
             r.kind == RK_AVENUE || r.kind == RK_BROADWAY ? 1.1f
             : high                                       ? 1.2f
                                                          : .7f,
             r.kind == RK_BROADWAY ? C(HOT)
             : high                ? C(0xc8bba2)
                                   : road);
      }
    for (float x : {BR_TOWER_E, BR_TOWER_W})
      for (float s : {-1.f, 1.f}) rect(x - 5, BR_Z + s * 15 - 4, x + 5, BR_Z + s * 15 + 4, C(0xb0563a));
  }
  // Outlines of the great buildings, each in a warmer tone than the rows around it.
  void special(const Block &b) {
    const vec4 c = Ink::C(0x5c4b37), hi = Ink::C(0x8f7043), g = Ink::C(GREEN);
    const float x0 = b.x0 + 6, x1 = b.x1 - 6, z0 = b.z0 + 6, z1 = b.z1 - 6, cx = (x0 + x1) * .5f, cz = (z0 + z1) * .5f;
    auto whole = [&](vec4 k) {
      for (auto &p : b.pad) fill(insetPoly(p, [](vec2) { return 6.f; }), k);
    };
    switch (b.special) {
      case BK_GARDEN:
        rect(cx + 34, z0, x1, z1, c);
        disc(cx - 14, cz, 34, hi, 25);
        break;
      case BK_BRYANT:
        if (b.n == 41) break;
        {
          float a = avX(b.i) + avHW(b.i), e = avX(b.i + 1) - avHW(b.i + 1), t = b.z0, u = b.z1;
          rect(a, t, e, u, Ink::C(WALK));
          rect(a + 7, t + 8, a + 84, u - 8, g);
          rect(a + 18, t + 22, a + 74, u - 22, Ink::C(0x4c7a40));
          rect(a + 96, t + 10, e - 8, u - 10, hi);
        }
        break;
      case BK_EMPIRE:
        whole(c);
        rect(cx - 8, cz - 16, cx + 46, cz + 16, hi);
        break;
      case BK_ROCK:
        whole(c);
        if (b.n == 49)
          rect(x0 + 8, cz - 11, cx + 8, cz + 11, hi);
        else
          rect(x0 + 6, z0 + 4, x0 + 40, z1 - 4, hi);
        rect(cx + 18, cz - 9, x1 - 8, cz + 9, Ink::C(WALK));
        break;
      case BK_PATRICK:
        rect(x0, cz - 13, x1 - 40, cz + 13, hi);
        rect(cx - 2, cz - 22, cx + 14, cz + 22, hi);
        break;
      case BK_CIRCLE:
        whole(c);
        break;
      case BK_JAVITS:
        rect(x0 + 4, z0 - 4, x1 - 4, z1 + 4, Ink::C(0x465a5c));
        rect(x0 + 30, z0 - 4, x1 - 30, z1 + 4, Ink::C(0x5a7376));
        break;
      case BK_CHRYSLER:
        whole(c);
        rect(x0 + 12, cz - 15, x0 + 42, cz + 15, hi);
        break;
      case BK_CENTRAL:
        whole(c);
        rect(x0 + 10, z0 + 4, x1 - 60, z1 - 4, hi);
        break;
      case BK_LEVER:
        rect(x0, z0 + 8, x0 + 60, z1 - 8, c);
        rect(cx + 20, z0, x1, z1, c);
        break;
      default:
        whole(c);
    }
  }
  void cut(vec2 at, float r) {
    GLint a = part.empty() ? 0 : part.back().first + part.back().n;
    if ((GLint)vb.size() > a) part.push_back({at, r, a, (GLsizei)((GLint)vb.size() - a)});
  }  // closes a piece of the drawing that can be left out when it is far away
  void init() {
    prog = makeProg("plan", VS_PLAN, FS_PLAN, "", false, false);
    build();
    cut({0, 0}, 1e9f);
    n = (GLsizei)vb.size();
    auto arrays = [](GLuint &a, GLuint &b) {
      glGenVertexArrays(1, &a);
      glGenBuffers(1, &b);
      glBindVertexArray(a);
      glBindBuffer(GL_ARRAY_BUFFER, b);
      static const int k[] = {2, 2, 3};
      size_t o = 0;
      for (int i = 0; i < 3; i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, k[i], GL_FLOAT, 0, sizeof(V), (void *)o);
        o += k[i] * 4;
      }
      glEnableVertexAttribArray(3);
      glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(V), (void *)o);
    };
    arrays(vao, vbo);
    glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STATIC_DRAW);
    arrays(rao, rbo);
    std::vector<V>().swap(vb);
    auto mid = [](int i, int k) { return vec2{avX(i) + AV_P * .5f, stZ(k) - ST_P * .5f}; };
    marks = {{"TIMES SQUARE", {bwayX(150), 150}, 0}, {"CENTRAL PARK", {520, -1105}, 0},       {"GRAND TERMINAL", mid(APARK, 42), 0},
             {"EMPIRE TOWER", mid(A6, 33), 0},       {"THE GARDEN", mid(A8, 33), 0},          {"HUDSON BRIDGE", {-880, BR_Z - 34}, 0},
             {"MERIDIAN CENTER", mid(A6, 49), 0},    {"CONVENTION CENTER", {-352, 798}, 0},   {"BUS TERMINAL", {176, 456}, 0},
             {"USS VIGILANCE", {-600, 46}, 0},       {"THE SKATE BLOCK", {0, 0}, 0},          {"COLUMBUS CIRCLE", {264, -912}, 1},
             {"PUBLIC LIBRARY", {735, 456}, 1},      {"HERALD SQUARE", {bwayX(960), 960}, 1}, {"POST OFFICE", mid(A9, 33), 1},
             {"CROWN TOWER", mid(ALEX, 42), 1},      {"ST. PATRICK'S", mid(A5, 50), 1},       {"THE CONCERT HALL", mid(A7, 56), 1},
             {"MODERN ART", mid(A6, 53), 1},         {"GRAND PLAZA", mid(A6, 58), 1},         {"SHIP TERMINAL", {-596, -273}, 1},
             {"HELIPORT", {-522, 946}, 1},           {"GREEN PIER", {-566, 191}, 1},          {"FERRIES", {-510, 495}, 1},
             {"QUARRY MOTOCROSS", {-1696, 606}, 0},  {"EXPORT TERMINAL", {-1208, 585}, 0},    {"CLIFF ROAD", {-1352, 110}, 1},
             {"MARINA", {-1222, -399}, 1},           {"COFFEE WORKS", {-1240, -165}, 1},      {"TANK FARM", {-1291, 830}, 1},
             {"SLANT TOWER", mid(ALEX, 53), 1}};
    if (gTown.on) {
      marks.clear();
      for (auto &d : gTown.poi)
        if (d.kind == 1) fixed.push_back({gTown.up({d.p.x, 1, d.p.y}), 0xff9a2a, BI_GAS, false, "GAS"});
        else if (d.kind == 4 && *gTown.text(d.name)) marks.push_back({gTown.text(d.name), d.p, 1});
      for (auto &t : gTown.thing)
        if (const TownLook &l = gTown.looks[t.look]; l.is("type", "skatepark"))
          fixed.push_back({gTown.up({t.p.x, 1, t.p.y}), 0x62d884, BI_SKATE, false, l.get("map")});
        else if (l.is("type", "garage"))
          fixed.push_back({gTown.up({t.p.x, 1, t.p.y}), 0x6ab0ff, BI_GARAGE, false, l.get("map")});
        else if (l.has("map"))
          marks.push_back({l.get("map"), t.p, 0});
    }
    for (int law = 0; law < 2; law++) {
      std::vector<const void *> seen;
      for (auto &j : gMap.node) {
        auto &r = player.refuge(j.p, law);
        if (std::find(seen.begin(), seen.end(), &r) != seen.end()) continue;
        seen.push_back(&r);
        fixed.push_back({r.p, law ? 0x3d7bffu : 0xf4f1e8u, law ? BI_PRECINCT : BI_HOSPITAL, false, r.name});
      }
    }
    fixed.push_back({startAt(), 0x62d884, BI_SKATE, false, gTown.on ? "THE SQUARE" : "THE SKATE BLOCK"});
  }

  // ---- views ----
  struct Eye {
    vec2 at{0, 0};
    float k = 1, a = 0;
    vec2 mid{0, 0};
    vec2 to(vec2 w) const {
      vec2 d = (w - at) * k;
      float c = cosf(a), s = sinf(a);
      return {mid.x + d.x * c - d.y * s, mid.y + d.x * s + d.y * c};
    }
    vec2 back(vec2 q) const {
      vec2 d = (q - mid) * (1 / k);
      float c = cosf(a), s = sinf(a);
      return {at.x + d.x * c + d.y * s, at.y - d.x * s + d.y * c};
    }
  };                                        // world point `at` lands on `mid`, k canvas units to the metre, turned by a
  void render(const Eye &e, float round, int what = 3) {  // round > 0 cuts a circle of that radius out of it. what: 1 the map, 2 the way to go
    ink.flush();
    glBindFramebuffer(GL_FRAMEBUFFER, ink.fb);
    glViewport(0, 0, ink.pw, ink.ph);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    float c = cosf(e.a) * e.k, s = sinf(e.a) * e.k, u = 1 / ink.px;
    prog.use();
    prog.v2("uX", c, -s);
    prog.v2("uY", s, c);
    prog.v2("uO", e.mid.x - c * e.at.x + s * e.at.y, e.mid.y - s * e.at.x - c * e.at.y);
    prog.v2("uScr", ink.W, ink.H);
    prog.f("uPpm", e.k * u);
    prog.v3("uRound", {e.mid.x * u, ink.ph - e.mid.y * u, round * u});
    if (round > 0) {
      glEnable(GL_SCISSOR_TEST);
      glScissor((int)((e.mid.x - round) * u) - 1, (int)(ink.ph - (e.mid.y + round) * u) - 1, (int)(2 * round * u) + 3, (int)(2 * round * u) + 3);
    }
    from.clear();
    many.clear();
    if (what & 1) {
      const float R_ = (round > 0 ? round : len(vec2{ink.W, ink.H}) * .5f) / e.k;
      const vec2 mid = e.back(round > 0 ? e.mid : vec2{ink.W * .5f, ink.H * .5f});
      auto draw = [&](const Part &q) {
        if (len(q.c - mid) < R_ + q.r) {
          if (!from.empty() && from.back() + many.back() == q.first)
            many.back() += q.n;
          else {
            from.push_back(q.first);
            many.push_back(q.n);
          }
        }
      };
      for (size_t i = 0; i < firstPath; i++) draw(part[i]);
      if (e.k >= PATH_ZOOM)
        pathSquares(mid, R_ + 140, R_ + 140, [&](const PathSquare &q) {
          if (q.piece >= 0) draw(part[q.piece]);
        });
      for (size_t i = pastPaths; i < part.size(); i++) draw(part[i]);
      glBindVertexArray(vao);
      glMultiDrawArrays(GL_TRIANGLES, from.data(), many.data(), (GLsizei)from.size());
    }
    if (rn && what & 2) {
      glBindVertexArray(rao);
      glDrawArrays(GL_TRIANGLES, 0, rn);
    }
    if (round > 0) glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
  }

  // ---- the way to go: worked out beside the frame, since it can take milliseconds ----
  Gps::Route route;
  std::vector<vec3> &way = route.way, on2;  // on2: from the goal on to where the job goes after it, for the big map
  std::future<Gps::Route> job;
  std::future<std::vector<vec3>> job2;
  vec3 from2{1e9f, 0, 0}, to2{1e9f, 0, 0};
  float wayT = 9;
  vec3 wayTo{1e9f, 0, 0}, wayAsk{1e9f, 0, 0};
  size_t wayAt = 0;
  static vec3 facing(vec3 else_ = {0, 0, 0}) { return hero.riding() && hero.veh >= 0 ? norm(flat(cars.v[hero.veh].fwd()) + vec3{1e-4f, 0, 0}) : else_; }
  void onward() {
    if (job2.valid()) {
      if (job2.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
      on2 = job2.get();
    }
    if (!gDash.goalOn || !gDash.thenOn) return on2.clear(), void(from2.x = 1e9f);
    if (len(flat(gDash.goal - from2)) < 40 && len(gDash.then - to2) < 4) return;
    from2 = gDash.goal, to2 = gDash.then, on2.clear();
    job2 = std::async(std::launch::async, [a = from2, b = to2] { return gMap.route(a, b); });
  }
  void routing(float dt, vec3 from, vec3 head, bool whole = false) {
    onward();
    bool on = gDash.goalOn || gDash.pinOn;
    vec3 to = gDash.goalOn ? gDash.goal : gDash.pin;
    wayT += dt;
    if (job.valid() && job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
      route = job.get();
      wayTo = wayAsk;
      wayAt = 0;
    }
    if (!on) {
      route = Gps::Route();
      rn = 0;
      wayTo.x = 1e9f;
      wayT = 9;
      return;
    }
    float off = 0;
    if (way.size() > 1) {
      float best = 1e18f;
      size_t at = wayAt;
      for (size_t i = wayAt; i + 1 < way.size() && i < wayAt + 24; i++) {
        vec3 e = flat(way[i + 1] - way[i]), d = flat(from - way[i]);
        float t = sat(dot(d, e) / std::max(1e-3f, dot(e, e))), q = len(d - e * t);
        if (q < best) {
          best = q;
          at = i;
        }
      }
      wayAt = at;
      off = best;
    }
    if (!job.valid() && (len(to - wayTo) > 4 || wayT > 1.6f || (off > 30 && wayT > .5f))) {
      wayT = 0;
      wayAsk = to;
      job = std::async(std::launch::async, [from, to, head] {
        auto w = Gps::plan(from, to, head);
        if (!w.way.empty()) return w;
        vec3 q = to;
        float d = 1e9f;
        for (auto &n : gMap.node)
          if (len(flat(n.p - to)) < d) {
            d = len(flat(n.p - to));
            q = n.p;
          }
        return Gps::plan(from, q, head);
      });
    }
    std::vector<vec2> p;
    if (len(flat(to - from)) > 14 && way.size() > 1) {
      for (size_t i = wayAt + 1; i < way.size(); i++) p.push_back({way[i].x, way[i].z});
      vec2 me{from.x, from.z};
      if (!p.empty() && len(p[0] - me) > 1) p.insert(p.begin(), me);
      std::vector<vec2> q;
      for (vec2 v : p)
        if (q.empty() || len(v - q.back()) > 2.5f) q.push_back(v);
      p.swap(q);
      float L = 0, straight = len(flat(to - from));
      for (size_t i = 0; i + 1 < p.size(); i++) L += len(p[i + 1] - p[i]);
      if (!hero.riding() && straight < 130 && L > 2 * straight) p = {me, {to.x, to.z}};
    }  // on foot nobody walks round the block for the traffic's sake
    if (p.size() < 2 && !whole && gTown.on && gTown.outside(from) > 0) p = {{from.x, from.z}, {to.x, to.z}};  // past the border no lane leads back
    vb.clear();
    if (whole && on2.size() > 1) {
      std::vector<vec2> q;
      for (vec3 v : on2)
        if (q.empty() || len(vec2{v.x, v.z} - q.back()) > 2.5f) q.push_back({v.x, v.z});
      if (q.size() > 1) band(q, 3.2f, 5.2f, Ink::C(0x0c1c24)), band(q, 2.f, 3.f, Ink::C(0x6fc3dc));
    }
    if (p.size() > 1) {
      band(p, 3.4f, whole ? 5.6f : 3.1f, Ink::C(0x1b1403));
      band(p, 2.2f, whole ? 3.4f : 1.9f, Ink::C(gDash.goalOn ? WAY : 0xff5fa8));
    }
    rn = (GLsizei)vb.size();
    if (rn) {
      glBindBuffer(GL_ARRAY_BUFFER, rbo);
      glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STREAM_DRAW);
    }
  }

  // ---- blips ----
  static int iconOf(int b) {
    static const int k[] = {IC_DOT,    IC_FLAG, IC_PHONE, IC_COP,  IC_CAR,   IC_SPRAY, IC_PISTOL, IC_CROSS,
                            IC_SHIELD, IC_JOB,  IC_RAMP,  IC_CASH, IC_SKULL, IC_SMILE, IC_BOARD, IC_HOME, IC_PLANE, IC_HELI, IC_TANK, IC_STAR, IC_PUMP, IC_JOB, IC_LIFT, IC_BANK, IC_DOT, IC_STORY, IC_TRUCK, IC_FLAME};
    static_assert(sizeof k / sizeof *k == BI_N, "one for every kind");
    return b >= 0 && b < BI_N ? k[b] : (int)IC_DOT;
  }
  static bool pale(unsigned c) {
    vec3 k = rgb(c);
    return k.x * .3f + k.y * .6f + k.z * .1f > .42f;
  }
  void blip(float x, float y, const Blip &b, float t, float sz, float dy = 0, float a = 1) {
    if (b.icon == BI_COP) {
      bool r = fmodf(t, .5f) < .25f;
      ink.disc(x, y, sz * .42f, Ink::C(r ? 0xff3b2a : 0x3d7bff, a), sz * .12f, Ink::C(Ink::NIGHT));
      ink.disc(x, y, sz * .8f, Ink::C(r ? 0xff3b2a : 0x3d7bff, .18f * a));
      return;
    }
    if (b.icon == BI_DOT || b.icon == BI_KNOWN) {
      const bool him = b.icon == BI_KNOWN;  // a white rim: things that lie about are green dots too
      if (him) ink.disc(x, y, sz * .56f, Ink::C(Ink::NIGHT, a));
      ink.disc(x, y, sz * .40f, Ink::C(b.col, a), sz * .12f, Ink::C(him ? 0xffffff : Ink::NIGHT, him ? a : 1));
      return;
    }
    if (b.icon == BI_GOAL) {
      float q = fmodf(t, 1.1f) / 1.1f;
      ink.ring(x, y, sz * (.5f + .8f * q), 1.8f, Ink::C(b.col, (1 - q) * a));
    }
    vec4 dark = Ink::C(Ink::NIGHT, a), c = Ink::C(b.col, a);
    ink.box(x - sz * .56f, y - sz * .56f, sz * 1.12f, sz * 1.12f, sz * .30f, c, {0, 0, 0, -1}, sz * .09f, dark);
    ink.icon(iconOf(b.icon), x, y, sz * .74f, pale(b.col) ? dark : Ink::C(Ink::PAPER, a));
    if (fabsf(dy) > 5.5f) {
      Ink::Fx f;
      f.ol = 1.2f;
      ink.icon(IC_CHEV, x + sz * .82f, y + (dy > 0 ? -1.f : 1.f) * sz * .14f, sz * .52f, Ink::C(Ink::PAPER, a), f, dy > 0 ? 0 : PI);
    }
  }
  float zoom = 150, lead = 0;
  // ---- switches of the legend ----
  // One bit for each BlipIcon. off: what the player has switched off, kept in the save. need: what he looks for just now, see mapNeeds(): shown all the same,
  // but not what he has switched off by hand (quiet, in the save too).
  static constexpr int PATHS = 30, LINES = 99;  // paths use the last bit of map_off, buses have their own switch
  static_assert(BI_N <= PATHS, "leave a bit for paths");
  static constexpr long CAN = 1L << PATHS | 1L << BI_SPRAY | 1L << BI_GUN | 1L << BI_HOSPITAL | 1L << BI_PRECINCT | 1L << BI_JOB | 1L << BI_SKATE | 1L << BI_HOME | 1L << BI_PLANE | 1L << BI_HELI | 1L << BI_TANK | 1L << BI_SIGHT | 1L << BI_GAS | 1L << BI_WORK | 1L << BI_GARAGE | 1L << BI_BANK | 1L << BI_STORY | 1L << BI_TRUCK | 1L << BI_FIRE,
                        OFF0 = 1L << BI_HOME;
  static constexpr unsigned OWN = 0x5fe07a;  // his own houses, never hidden
  long off = OFF0, need = 0, quiet = 0;
  bool hidden(int ic) const { return (off & ~(need & ~quiet)) >> ic & 1; }
  static bool can(int ic) { return ic == LINES || (ic >= 0 && ic <= PATHS && CAN >> ic & 1); }
  bool shown(const Blip &b) const { return b.col == OWN || (!hidden(b.icon) && (!b.open || b.open())); }
  struct Row {
    int icon;
    float y;
  };
  std::vector<Row> rows;  // of the legend as drawn last
  float rowX = 1e9f;
  int pick = 0;  // the switch a pad has gone to, 0: its cursor is over the land
  void next(int d) {
    std::vector<int> can;
    for (auto &r : rows)
      if (Chart::can(r.icon)) can.push_back(r.icon);
    const int n = (int)can.size();
    if (!n) return;
    const int i = (int)(std::find(can.begin(), can.end(), pick) - can.begin());
    pick = can[i == n ? d > 0 ? 0 : n - 1 : (i + d + n) % n];
  }
  vec2 picked() const {
    for (auto &r : rows)
      if (pick && r.icon == pick) return {rowX + 27, r.y};
    return {ink.W * .5f, ink.H * .5f};
  }
  int row0 = 0;       // the row on which the button went down
  bool held = false;
  int rowAt(vec2 c) const {  // the icon of the row under the cursor, 0 none, -1 the legend beside a row
    if (c.x < rowX || rows.empty() || c.y > rows.back().y + 12) return 0;
    for (auto &r : rows)
      if (fabsf(c.y - r.y) < 11.5f && can(r.icon)) return r.icon;
    return -1;
  }
  // Names of the streets in the round window of a town. One stays at its place on the road for as long as that is in sight, or they would jump about.
  struct Said {
    int road, seg;
    vec2 at;
    std::string s;
    float a;
  };
  std::vector<Said> said_;
  std::vector<int> near_;
  double nearT = -9;
  static std::string brief(std::string s) {
    static const char *const K[][2] = {{" STREET", " ST"}, {" AVENUE", " AVE"}, {" ROAD", " RD"}, {" DRIVE", " DR"}, {" BOULEVARD", " BLVD"}, {" CRESCENT", " CRES"}, {" COURT", " CT"}, {" PLACE", " PL"}, {" LANE", " LN"},
                                       {" NORTH", " N"},   {" SOUTH", " S"},    {" EAST", " E"},   {" WEST", " W"}};
    for (auto &k : K)
      if (const size_t i = s.find(k[0]); i != std::string::npos && (i + strlen(k[0]) == s.size() || s[i + strlen(k[0])] == ' ')) s.replace(i, strlen(k[0]), k[1]);
    return s;
  }
  static vec2 mid2(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
  void streets(const Eye &e, vec3 p, float r, float dt) {
    const float fs = 10.5f;
    if (clock - nearT > .5 || clock < nearT) {
      nearT = clock;
      near_.clear();
      const float R_ = r / e.k * 1.5f;
      for (size_t i = 0; i < gTown.road.size(); i++) {
        const TownRoad &q = gTown.road[i];
        if (!*gTown.text(q.name) || q.p.size() < 2) continue;
        const vec3 &a = q.p[0], &b = q.p.back();
        if (std::min(a.x, b.x) - R_ - 400 > p.x || std::max(a.x, b.x) + R_ + 400 < p.x || std::min(a.z, b.z) - R_ - 400 > p.z || std::max(a.z, b.z) + R_ + 400 < p.z) continue;
        near_.push_back((int)i);
      }
      std::stable_sort(near_.begin(), near_.end(), [](int a, int b) { return gTown.road[a].rank < gTown.road[b].rank; });
    }
    struct Bar {
      vec2 a, b;
    };
    std::vector<Bar> bars{{e.to({p.x, p.z}), e.to({p.x, p.z})}};  // nothing over the arrow
    auto place = [&](const std::string &s, vec2 at, vec2 d, Bar &o) {
      const float w = ink.width(FN_DIN, fs, s, .02f) * .5f;
      const vec2 q = e.to(at);
      o = {q - d * w, q + d * w};
      if (len(o.a - e.mid) > r - 7 || len(o.b - e.mid) > r - 7) return false;
      for (auto &b : bars)
        for (float u : {0.f, .5f, 1.f})
          for (float v : {0.f, .25f, .5f, .75f, 1.f})
            if (len(mid2(b.a, b.b, u) - mid2(o.a, o.b, v)) < fs * 1.25f) return false;
      return true;
    };
    auto dir = [&](const TownRoad &q, int i) {
      const vec2 d = e.to({q.p[i].x, q.p[i].z}) - e.to({q.p[i - 1].x, q.p[i - 1].z});
      const float l = len(d);
      return l > 1e-3f ? d * (1 / l) : vec2{1, 0};
    };
    Bar o;
    for (size_t i = 0; i < said_.size();) {
      Said &q = said_[i];
      const bool ok = place(q.s, q.at, dir(gTown.road[q.road], q.seg), o);
      if (ok) bars.push_back(o);
      q.a += (ok ? 1 : -1) * dt * 4;
      if (q.a <= 0)
        said_.erase(said_.begin() + i);
      else
        q.a = std::min(q.a, 1.f), i++;
    }
    for (int id : near_) {
      if (said_.size() >= 6) break;
      const TownRoad &q = gTown.road[id];
      const std::string s = brief(gTown.text(q.name));
      bool has = false;
      for (auto &k : said_) has |= k.s == s;
      if (has) continue;
      for (int i = 1; i < (int)q.p.size() && !has; i++) {
        const vec2 A{q.p[i - 1].x, q.p[i - 1].z}, B{q.p[i].x, q.p[i].z};
        const int n = 1 + (int)(len(B - A) / 25);
        if (len(B - A) * e.k < 14) continue;
        for (int k = 0; k < n && !has; k++)
          if (const vec2 at = mid2(A, B, (k + .5f) / n); place(s, at, dir(q, i), o)) said_.push_back({id, i, at, s, .02f}), bars.push_back(o), has = true;
      }
    }
    for (auto &q : said_) {
      const vec2 d = dir(gTown.road[q.road], q.seg), c = e.to(q.at);
      float rot = atan2f(d.y, d.x);
      if (rot > PI / 2) rot -= PI;
      if (rot < -PI / 2) rot += PI;
      Ink::Fx fx;
      fx.ol = 2.2f;
      fx.oc = Ink::C(0x17161c, .9f * q.a);
      fx.track = .02f;
      Ink::Turn t(ink, c.x, c.y, rot);
      ink.text(FN_DIN, fs, c.x, c.y, Ink::C(0xffffff, q.a), q.s, 0, fx);
    }
  }
  double clock = 0;
  static void quarter(int i, vec2 p, float r) {  // N E S W
    static const char *n[] = {"N", "E", "S", "W"};
    ink.disc(p.x, p.y, r, Ink::C(i ? Ink::NIGHT : Ink::CAB), 1.4f, Ink::C(i ? Ink::CAB : Ink::NIGHT));
    ink.text(FN_CAPS, r * 1.35f, p.x, p.y, Ink::C(i ? Ink::PAPER : Ink::NIGHT), n[i], 0);
  }
  // What lies past the border in the round window: fields and the roads that run on, then squares of them go, as in edge.h. The big map shows nothing of it.
  static float dice(int a, int b) {
    uint32_t h = (uint32_t)a * 73856093u ^ (uint32_t)b * 19349663u;
    return h ^= h >> 13, h *= 2246822519u, h ^= h >> 15, (h & 0xffff) / 65536.f;
  }
  void inRound(std::vector<vec2> q, vec2 c, float r, vec4 col) {  // a convex piece of it, cut to the circle
    bool out = false;
    for (vec2 v : q) out |= len(v - c) > r;
    constexpr int N = 40;
    for (int i = 0; out && i < N && q.size() > 2; i++) {
      const vec2 n{cosf(TAU * i / N), sinf(TAU * i / N)};
      if (std::none_of(q.begin(), q.end(), [&](vec2 p) { return dot(p - c, n) > r; })) continue;
      std::vector<vec2> o;
      for (size_t j = 0; j < q.size(); j++) {
        const vec2 a = q[j], b = q[(j + 1) % q.size()];
        const float u = r - dot(a - c, n), v = r - dot(b - c, n);
        if (u >= 0) o.push_back(a);
        if ((u >= 0) != (v >= 0)) o.push_back(a + (b - a) * (u / (u - v)));
      }
      q.swap(o);
    }
    if (q.size() > 2) ink.poly(q, col);
  }
  void beyond(const Eye &e, float r, float t) {
    float C = 16;
    while (C * e.k < 6) C *= 2;  // from fast and high he sees more land, not more squares
    const float see = r / e.k + C;
    const vec3 f = rgb(0x46573c);  // as the map has grass; Ink::C() would turn it to pine
    const float X0 = e.at.x - 2 * see, X1 = e.at.x + 2 * see, Z0 = e.at.y - 2 * see, Z1 = e.at.y + 2 * see, u0 = clampf(gTown.x0, X0, X1), u1 = clampf(gTown.x1, X0, X1);
    for (vec4 q : {vec4{X0, Z0, gTown.x0, Z1}, vec4{gTown.x1, Z0, X1, Z1}, vec4{u0, Z0, u1, gTown.z0}, vec4{u0, gTown.z1, u1, Z1}})
      if (q.z > q.x && q.w > q.y) inRound({e.to({q.x, q.y}), e.to({q.z, q.y}), e.to({q.z, q.w}), e.to({q.x, q.w})}, e.mid, r, {f.x, f.y, f.z, 1});
    for (auto &w : gTown.ways) {
      if (w.hi.x < e.at.x - see || w.lo.x > e.at.x + see || w.hi.y < e.at.y - see || w.lo.y > e.at.y + see) continue;
      for (size_t i = 1; i < w.p.size(); i++)
        if (gTown.past(w.p[i].x, w.p[i].y)) {
          const vec2 a = e.to(w.p[i - 1]), b = e.to(w.p[i]), d = norm(b - a), n = vec2{-d.y, d.x} * std::max(.8f, w.hw * e.k), o = d * .7f;  // o: a little over the joint
          if (std::min(len(a - e.mid), len(b - e.mid)) < r + 10) inRound({a - o - n, b + o - n, b + o + n, a - o + n}, e.mid, r, Ink::C(w.rank < 2 ? 0xc89a5a : w.rank < 4 ? 0xb4aea4 : ROAD));  // as the city's
        }
    }
    const int a0 = (int)floorf((e.at.x - see - gTown.x0) / C), a1 = (int)floorf((e.at.x + see - gTown.x0) / C), b0 = (int)floorf((e.at.y - see - gTown.z0) / C), b1 = (int)floorf((e.at.y + see - gTown.z0) / C);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) {
        const float x = gTown.x0 + a * C, z = gTown.z0 + b * C, d = gTown.outside(x + C / 2, z + C / 2);
        if (d <= EdgeAt::GO0 || smooth(EdgeAt::GO0, EdgeAt::GO1, d) < .04f + .9f * dice(a, b)) continue;
        const vec2 q[4] = {e.to({x, z}), e.to({x + C, z}), e.to({x + C, z + C}), e.to({x, z + C})};
        if (len(e.to({x + C / 2, z + C / 2}) - e.mid) > r + C * e.k) continue;
        inRound({q[0], q[1], q[2], q[3]}, e.mid, r, Ink::C(0x04080a));
        const float on = .5f * (1 - smooth(EdgeAt::END - 340, EdgeAt::END, d)) * (dice(a + (int)(t * 9), b) < .06f ? 2 : 1);
        if (d < EdgeAt::END && on > .01f)
          for (int k : {0, 3})
            if (len(q[k] - e.mid) < r - 1 && len(q[(k + 1) % 4] - e.mid) < r - 1) ink.line(q[k], q[(k + 1) % 4], 1, Ink::C(0x3cff7a, on));
      }
  }
  void static_(vec2 c, float r, float k, float t) {  // the device itself gives up. k: how far
    const int n = (int)(t * 14);
    for (int i = 0; i < 7; i++) {
      if (dice(n, i) > k * .75f) continue;
      const float y = (dice(n, i + 20) * 2 - 1) * r * .95f, h = 1.5f + 9 * dice(n, i + 40) * k, w = sqrtf(std::max(0.f, r * r - (fabsf(y) + h) * (fabsf(y) + h))), f = dice(n, i + 60) * 2 - 1;
      if (w < 4) continue;
      const float x0 = f < 0 ? -w : -w + 2 * w * f * .7f, x1 = f < 0 ? w + 2 * w * f * .7f : w;
      static const unsigned col[] = {0x3cff7a, 0x04080a, 0xff3c8a, 0x04080a, 0x3cc8ff, 0xe8ffe8, 0x04080a};
      ink.box(c.x + x0, c.y + y - h / 2, x1 - x0, h, 0, Ink::C(col[i], (i & 1 ? .85f : .38f) * std::min(1.f, .3f + k)));
    }
    for (float y = -r + 2; y < r; y += 3)
      if (const float w = sqrtf(std::max(0.f, r * r - y * y)); w > 2) ink.box(c.x - w, c.y + y, 2 * w, 1, 0, Ink::C(0, .22f * k));
  }
#include "mall_map.inc"
  // The round window at the lower left: up is where the camera looks.
  void radar(const Snap &s, const View &v, float dt, float cx, float cy, float r, float a) {
    clock += dt;
    const float t = (float)clock;
    float sp = len(flat(s.vel));
    bool ride = s.mode == PM_CAR || s.mode == PM_BIKE;
    const MallPaths *floor = ::W.mallAt(s.pos);
    zoom = damp(zoom, floor ? 49 + 1.8f * sp : ride ? 135 + 4.2f * sp : s.mode == PM_BOARD ? 105 + 3 * sp : 90 + 3 * sp, 1.6f, dt);
    lead = damp(lead, ride ? .34f : .12f, 2, dt);
    vec3 f = v.at - v.eye;
    float yaw = atan2f(f.z, f.x);
    vec3 to = flat(f);
    routing(dt, s.pos, facing(sp > 3 ? norm(flat(s.vel)) : norm(to)));
    Eye e;
    e.k = r / zoom;
    e.a = -PI / 2 - yaw;
    e.mid = {cx, cy};
    vec2 fw{cosf(yaw), sinf(yaw)};
    e.at = vec2{s.pos.x, s.pos.z} + fw * (lead * zoom);
    if (a < .02f) return;
    const float past = gTown.on ? gTown.outside(s.pos) : 0, bad = smooth(EdgeAt::GO0 - 170, EdgeAt::END - 150, past);  // bad: how far it has given up
    const bool rim = gTown.on && std::min({e.at.x - gTown.x0, gTown.x1 - e.at.x, e.at.y - gTown.z0, gTown.z1 - e.at.y}) < r / e.k;
    const bool jump = bad > 0 && dice((int)(t * 14), 7) < bad * .3f;
    if (jump) e.a += (dice((int)(t * 14), 8) - .5f) * .9f * bad, e.at = e.at + vec2{dice((int)(t * 14), 9) - .5f, dice((int)(t * 14), 10) - .5f} * (60 * bad);
    ink.shade(cx - r - 5, cy - r - 2, 2 * r + 10, 2 * r + 12, r + 6, 9, Ink::C(0, .45f));
    ink.disc(cx, cy, r + 5, Ink::C(Ink::NIGHT));
    ink.disc(cx, cy, r, Ink::C(WATER));
    render(e, r - .5f, rim ? 1 : 3);
    if (rim) beyond(e, r - .5f, t), render(e, r - .5f, 2);
    if (floor) mallPlan(e, r - 1, *floor);
    else if (gTown.on) streets(e, s.pos, r, dt);
    if (gDash.search) {
      vec2 q = e.to({gDash.searchAt.x, gDash.searchAt.z});
      float R_ = gDash.searchR * e.k, d = len(q - e.mid);
      if (d < R_ + r) {
        int m = 40;
        for (int i = 0; i < m; i++) {
          float u = TAU * i / m, w = TAU * (i + .55f) / m;
          vec2 A{q.x + cosf(u) * R_, q.y + sinf(u) * R_}, B{q.x + cosf(w) * R_, q.y + sinf(w) * R_};
          if (len(A - e.mid) < r - 2 && len(B - e.mid) < r - 2) ink.line(A, B, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
        }
      }
    }
    if (bad > 0) static_({cx, cy}, r, bad, t);
    ink.ring(cx, cy, r - 1, 5, Ink::C(0, .20f));
    ink.ring(cx, cy, r + 2.2f, 4.6f, Ink::C(Ink::NIGHT));
    ink.ring(cx, cy, r + 3.4f, 1.3f, Ink::C(Ink::CAB, .95f));
    auto show = [&](const Blip &b, bool rim, float sz) {
      vec2 q = e.to({b.p.x, b.p.z}), d = q - e.mid;
      float L = len(d), R_ = r - sz * .34f;
      if (L > R_) {
        if (!rim) return;
        q = e.mid + d * (R_ / L);
      }
      blip(q.x, q.y, b, t, sz * (L > R_ ? .88f : 1), L > R_ ? 0 : b.p.y - s.pos.y);
    };
    for (auto &b : fixed)
      if (len(flat(b.p - s.pos)) < zoom * 1.5f && shown(b)) show(b, b.edge, 15);
    for (auto &b : gDash.blips)
      if (b.icon != BI_COP && shown(b)) show(b, b.edge, b.icon == BI_DOT || b.icon == BI_KNOWN ? 13 : 16);
    for (auto &b : gDash.blips)
      if (b.icon == BI_COP) show(b, b.edge, 14);
    if (gDash.pinOn) {
      vec2 q = e.to({gDash.pin.x, gDash.pin.z}), d = q - e.mid;
      if (len(d) > r - 5) q = e.mid + d * ((r - 5) / len(d));
      Ink::Fx k;
      k.ol = 1.8f;
      ink.icon(IC_PIN, q.x, q.y - 7, 20, Ink::C(0xff5fa8), k);
    }
    if (gDash.goalOn) show({gDash.goal, 0xffc531, BI_GOAL, true, nullptr}, true, 18);
    for (int i = 4; i-- > 0;) {  // north last, on top
      const float q = -PI / 2 + e.a + i * PI / 2;
      quarter(i, {cx + cosf(q) * (r + 2), cy + sinf(q) * (r + 2)}, i ? 8.f : 9.f);
    }
    vec2 me = e.to({s.pos.x, s.pos.z});
    if (bad > .15f)
      for (int i : {-1, 1}) ink.icon(IC_ARROW, me.x + i * (jump ? 5.f : 1.8f) * bad, me.y, 17, Ink::C(i < 0 ? 0xff3c8a : 0x3cc8ff, .8f), Ink::Fx(), s.heading + e.a + PI / 2);
    Ink::Fx fx;
    fx.ol = 1.8f;
    fx.drop = 1.2f;
    ink.icon(IC_ARROW, me.x, me.y, 17, Ink::C(0xffffff), fx, s.heading + e.a + PI / 2);
  }

  // ---- the big map ----
  vec2 look{0, 0}, cur{640, 360};
  float mag = .3f, magTo = .3f, openT = 0;
  bool drag = false, moved = false;
  vec2 grabAt{0, 0}, grabLook{0, 0};
  Eye eye;
  bool leaps = false;  // he has earned beam.h, so the keys may stand below the map
  bool armed = false, beamed = false;  // the next click is for beam.h; it has come, at beamTo
  vec2 beamTo{0, 0};
  std::string flash;
  float flashT = 9;
  struct Box {
    float x, y, w, h;
  };
  std::vector<Box> used;
  bool room(float x, float y, float w, float h, bool keep = true) {
    for (auto &b : used)
      if (x < b.x + b.w && b.x < x + w && y < b.y + b.h && b.y < y + h) return false;
    if (keep) used.push_back({x, y, w, h});
    return true;
  }
  bool flies = false;
  vec2 flyTo{0, 0};
  void fit(vec2 lo, vec2 hi, float x0, float y0, float x1, float y1) {  // that part of the land glides into that part of the screen
    magTo = clampf(std::min((x1 - x0) / (hi.x - lo.x + 1), (y1 - y0) / (hi.y - lo.y + 1)), least(), .9f);
    flyTo = (lo + hi) * .5f - vec2{(x0 + x1 - ink.W) * .5f, (y0 + y1 - ink.H) * .5f} * (1 / magTo);
    flies = true;
  }
  float least() const { return std::max(ink.H / (MAP_Z1 - MAP_Z0 + 60), ink.W / (MAP_X1 - MAP_X0 + 260)); }
  void open(vec3 p) {
    openT = 0;
    armed = beamed = flies = false;
    look = {p.x, p.z};
    magTo = .62f;
    mag = .9f;
    drag = false;
    cur = {ink.W * .5f, ink.H * .5f};
    pick = 0;
    if (gDash.goalOn || gDash.pinOn) {  // all of the way in one view
      vec2 lo = look, hi = look;
      for (vec3 q : {gDash.goalOn ? gDash.goal : gDash.pin, gDash.goalOn && gDash.thenOn ? gDash.then : p}) lo = {std::min(lo.x, q.x), std::min(lo.y, q.z)}, hi = {std::max(hi.x, q.x), std::max(hi.y, q.z)};
      magTo = std::max(least(), std::min(.62f, std::min((ink.W - 560) / (hi.x - lo.x + 1), (ink.H - 250) / (hi.y - lo.y + 1))));
      mag = magTo * 1.25f, look = (lo + hi) * .5f;
    }
  }
  // One frame of handling it. mv: held direction keys; zm: +1 in, -1 out; mouse in canvas units; press is held, click a finished press that did not drag.
  // Returns true when a sound should tick.
  int steer(float dt, vec2 mv, float zm, float wheel, vec2 mouse, bool mouseMoved, bool press, bool click, bool ok) {
    openT += dt;
    flashT += dt;
    int snd_ = 0;
    magTo = clampf(magTo * expf(zm * 1.7f * dt + wheel * .12f), least(), gTown.on ? 5 : 2.4f);
    if (mouseMoved) cur = mouse;
    vec2 before = view().back(cur);
    mag = damp(mag, magTo, 12, dt);
    vec2 after = view().back(cur);
    if (zm != 0 || wheel != 0 || len(mv) > 0 || drag) flies = false;
    if (flies) look = {damp(look.x, flyTo.x, 12, dt), damp(look.y, flyTo.y, 12, dt)}, flies = len(look - flyTo) * mag > .5f;
    else if (openT > .4f) look = look + (before - after);  // zooms about the cursor
    if (len(mv) > 0) {
      look = look + mv * (dt * 620 / mag);
    }
    const int row = rowAt(cur);
    const bool begins = (press || click) && !held;  // both when it went down and up between two pictures
    if (begins) row0 = row, moved = false;
    held = press;
    if (press && !drag && begins && !row) {
      drag = true;
      moved = false;
      grabAt = cur;
      grabLook = look;
    }
    if (!press) drag = false;
    if (drag) {
      if (len(cur - grabAt) > 5) moved = true;
      if (moved) look = grabLook - (cur - grabAt) * (1 / mag);
    }
    float hx = ink.W * .5f / mag, hz = ink.H * .5f / mag, x0 = MAP_X0 - 130, x1 = MAP_X1 + 130, z0 = MAP_Z0 - 30, z1 = MAP_Z1 + 30;
    look.x = x1 - x0 < 2 * hx ? (x0 + x1) * .5f : clampf(look.x, x0 + hx, x1 - hx);
    look.y = z1 - z0 < 2 * hz ? (z0 + z1) * .5f : clampf(look.y, z0 + hz, z1 - hz);
    if (row == LINES && ((click && row0 == row) || ok)) return busToggle(), busShown() ? 1 : 2;
    if (row > 0 && ((click && row0 == row) || ok)) {
      const long bit = 1L << row;
      return hidden(row) ? (off &= ~bit, quiet &= ~bit, 1) : (off |= bit, quiet |= bit, 2);
    }
    if (armed && !row && ((click && !moved && !row0) || ok)) return armed = false, beamed = true, beamTo = view().back(cur), 0;
    if (!row && ((click && !moved && !row0) || ok) && busPress(*this)) return 1;
    if (!row && ((click && !moved && !row0) || ok)) {
      vec2 w = view().back(cur);
      if (gDash.pinOn && len(view().to({gDash.pin.x, gDash.pin.z}) - cur) < 16) {
        gDash.pinOn = false;
        flash = "PIN REMOVED";
        snd_ = 2;
      } else {
        vec3 p{w.x, 0, w.y};
        float bd = 15;
        auto near = [&](const Blip &b) {
          float d = len(view().to({b.p.x, b.p.z}) - cur);
          if (d < bd) {
            bd = d;
            p = b.p;
          }
        };
        for (auto &b : fixed)
          if (shown(b)) near(b);
        for (auto &b : gDash.blips)
          if (b.icon != BI_COP && shown(b)) near(b);
        p.y = std::max(0.f, W.ground(p.x, p.z, 200).y);
        gDash.pin = p;
        gDash.pinOn = true;
        flash = "PIN SET";
        snd_ = 1;
      }
      flashT = 0;
      wayT = 9;
    }
    return snd_;
  }
  Eye view() const {
    Eye e;
    e.at = look;
    e.k = mag;
    e.a = 0;
    e.mid = {ink.W * .5f, ink.H * .5f};
    return e;
  }
  void name(Face f, float sz, vec2 at, vec4 c, const std::string &s, float rot, float track, float pad = 3, bool must = false, float ol = 2) {
    vec2 q = eye.to(at);
    float w = ink.width(f, sz, s, track) + pad * 2, h = sz * .9f + pad * 2;
    if (q.x + w < 0 || q.y + w < 0 || q.x - w > ink.W || q.y - w > ink.H) return;
    const vec2 d{cosf(rot), sinf(rot)};
    const int n = rot != 0 ? 1 + (int)((w - h) / (h * .8f)) : 1;  // slanting: a row of little boxes, or a street would block the corner it only points at
    auto fits = [&] {
      for (int i = 0; i < n; i++) {
        const vec2 c = n > 1 ? q + d * ((w - h) * ((float)i / (n - 1) - .5f)) : q;
        const float bw = n > 1 ? h : w;
        if (!room(c.x - bw * .5f, c.y - h * .5f, bw, h, false)) return false;
      }
      return true;
    };
    if (!fits() && !must) return;
    for (int i = 0; i < n; i++) {
      const vec2 c = n > 1 ? q + d * ((w - h) * ((float)i / (n - 1) - .5f)) : q;
      const float bw = n > 1 ? h : w;
      used.push_back({c.x - bw * .5f, c.y - h * .5f, bw, h});
    }
    Ink::Fx fx;
    fx.ol = ol;
    fx.oc = Ink::C(0x17161c, .85f);
    fx.track = track;
    Ink::Turn t(ink, q.x, q.y, rot);
    ink.text(f, sz, q.x, q.y, c, s, 0, fx);
  }
  // Buildings, from where they can be told apart; lighter those one can live in. A tile nobody has asked for yet takes a moment to unpack: two a picture.
  static constexpr float CLOSE = 1.3f;
  const char *leave = "Back";  // what M does
  void houses() {
    const float hx = ink.W * .5f / mag + 20, hz = ink.H * .5f / mag + 20;
    int fresh = 0;
    for (int b = gTown.iz(look.y - hz); b <= gTown.iz(look.y + hz); b++)
      for (int a = gTown.ix(look.x - hx); a <= gTown.ix(look.x + hx); a++) {
        if (!gTown.tile[(size_t)b * gTown.nx + a].load() && fresh++ > 1) continue;
        for (auto &h : gTown.get(a, b).house) {
          if (h.y0 > 0 || h.p.empty() || fabsf(h.p[0].x - look.x) > hx + 40 || fabsf(h.p[0].y - look.y) > hz + 40) continue;
          const vec4 c = Ink::C(Kit::dwelling(h) || gTown.looks[h.look].has("home") ? 0x8c7f69 : 0x5e5a66);
          for (auto &q : h.part) {
            std::vector<vec2> p;
            for (uint8_t i : q) p.push_back(eye.to(h.p[i]));
            if (p.size() > 2) ink.poly(p, c);
          }
        }
      }
  }
  void big(const Snap &s, float dt) {
    clock += dt;
    const float t = (float)clock, W_ = ink.W, H = ink.H, a = smooth(0, .22f, openT);
    eye = view();
    routing(dt, s.pos, facing(), true);
    ink.box(0, 0, W_, H, 0, Ink::C(WATER));
    render(eye, 0);
    if (gTown.on && mag > CLOSE) houses();
    busUnder(*this);
    used.clear();
    const float k = mag;
    // panels first, so that names keep clear of them
    const float lw = 214, lx = W_ - lw - 24;
    std::vector<std::pair<int, std::string>> leg;
    std::vector<unsigned> lc;
    static const char *what[] = {"",         "Destination", "Phone job", "Police", "Vehicle", "Spray shop", "Weapons", "Hospital", "Police station",
                                 "Side job", "Stunt",       "Money",     "Enemy",  "Friend",  "Skate spot", "House for sale", "Plane", "Helicopter", "Tank", "Sight", "Gas station", "Shift job", "Garage", "Bank", "Player you know", "Story", "Truck job", "Fire station"};
    static_assert(sizeof what / sizeof *what == BI_N, "a name for every kind");
    auto note = [&](const Blip &b) {
      if (b.icon <= 0 || b.icon >= BI_N) return;
      for (auto &q : leg)
        if (q.first == b.icon) return;
      leg.push_back({b.icon, what[b.icon]});
      lc.push_back(b.col);
    };
    if (gDash.goalOn) note({gDash.goal, 0xffc531, BI_GOAL, true, nullptr});
    for (auto &b : gDash.blips) note(b);
    for (auto &b : fixed) note(b);
    if (!squares.empty()) leg.push_back({PATHS, "Paths and trails"}), lc.push_back(PATH);
    if (busCan()) leg.push_back({LINES, "Bus lines"}), lc.push_back(0xe2574c);
    const float lh = 62 + (leg.size() + 1) * 23.f, ly = 24;
    used.push_back({lx - 4, ly - 4, lw + 8, lh + 8});
    used.push_back({0, 0, 330, 104});
    used.push_back({0, H - 62, W_, 62});
    for (auto &b : fixed) {
      if (!shown(b)) continue;
      vec2 q = eye.to({b.p.x, b.p.z});
      used.push_back({q.x - 11, q.y - 11, 22, 22});
    }
    for (auto &b : gDash.blips) {
      if (!shown(b)) continue;
      vec2 q = eye.to({b.p.x, b.p.z});
      used.push_back({q.x - 11, q.y - 11, 22, 22});
    }
    struct Tag {
      vec2 dot, at;
      const Blip *b;
      std::string s;
    };
    std::vector<Tag> tags;
    for (auto &b : gDash.blips) {  // always there, so they have to find room before the names of streets take it
      if (b.icon != BI_KNOWN || !b.name) continue;
      const vec2 p = eye.to({b.p.x, b.p.z});
      vec2 q{clampf(p.x, 44, W_ - 44), clampf(p.y, 118, H - 84)};  // who is off this picture stands at its edge, or nobody would know which way to look
      if (q.x > lx - 20 && q.y < ly + lh + 14) q.x = lx - 20;
      const bool out = len(q - p) > 1;
      const std::string s_ = !out ? b.name : b.name + fmt(len(b.p - s.pos) < 995 ? ", %.0f m" : ", %.1f km", len(b.p - s.pos) < 995 ? roundf(len(b.p - s.pos) / 10) * 10 : len(b.p - s.pos) / 1000);
      const float w = ink.width(FN_CAPS, 15, s_), R = 14 + w * .5f;
      const vec2 to[] = {{R, 0}, {-R, 0}, {0, -19}, {0, 19}, {R, -18}, {R, 18}, {-R, -18}, {-R, 18}, {R, -36}, {R, 36}, {-R, -36}, {-R, 36}};
      const auto in = [&](vec2 c) { return c.x - w * .5f > 8 && c.x + w * .5f < W_ - 8; };
      vec2 o = q + (in(q + to[0]) ? to[0] : to[1]);
      for (auto &d : to)
        if (const vec2 c = q + d; in(c) && room(c.x - w * .5f - 2, c.y - 8, w + 4, 16)) {
          o = c;
          break;
        }
      used.push_back({q.x - 11, q.y - 11, 22, 22});
      tags.push_back({q, o, &b, s_});
    }
    const vec2 at[] = {{W_ * .5f, 26}, {W_ - 26, H * .5f}, {W_ * .5f, H - 82}, {26, H * .5f}};  // north, east, south, west
    for (auto &q : at) used.push_back({q.x - 17, q.y - 17, 34, 34});
    // names: places, then districts, then streets where there is room
    for (int tier = 0; tier < (k > .7f ? 2 : 1); tier++)
      for (auto &m : marks)
        if (m.tier == tier) name(FN_CAPS, tier ? 11.5f : 13, m.p, Ink::C(tier ? 0xf0dcb4 : 0xffe2a0), m.name, 0, .02f, 4);
    struct D {
      const char *n;
      vec2 p;
    };
    if (!gTown.on) {
    static const D ds[] = {
        {"HELL'S KITCHEN", {-60, -330}}, {"THEATER DISTRICT", {440, -228}}, {"GARMENT DISTRICT", {330, 720}},    {"MIDTOWN", {790, 114}},
        {"MIDTOWN EAST", {1300, -420}},  {"TURTLE BAY", {1580, 114}},       {"PALISADE HEIGHTS", {-1600, -520}}, {"HUDSON PIERS", {-420, 560}},
        {"MURRAY HILL", {1320, 800}}};
    for (auto &d : ds) name(FN_MARK, clampf(24 * sqrtf(k / .5f), 17, 38), d.p, Ink::C(0xffffff, .80f), d.n, 0, .06f, 5);
    for (float z : {k < .55f ? 40.f : -330.f, 560.f})
      if (k >= .55f || z < 100) name(FN_DIN, 27, {-900, z}, Ink::C(0x7fb4c9, .9f), "HUDSON RIVER", -PI / 2, .30f, 4);
    name(FN_DIN, 24, {1960, 40}, Ink::C(0x7fb4c9, .9f), "EAST RIVER", -PI / 2, .30f, 2);
    const float fs = clampf(10.5f * sqrtf(k / .45f), 9.6f, 15);
    auto road = [&](vec2 at, const std::string &s_, float hw, float rot, float tr) {
      bool in = 2 * hw * k > fs * .72f;
      name(FN_DIN, fs, at, in ? Ink::C(0x1d1a20) : Ink::C(Ink::PAPER, .86f), s_, rot, tr, 1.5f, false, in ? 0 : 2);
    };  // on the road itself where it is wide enough, outlined where it is not
    int step = k > 1.1f ? 3 : k > .55f ? 6 : 9;
    for (int i = 0; i < AV_N; i++)
      for (int n_ = 59 - (i * 2) % step; n_ > ST_LO; n_ -= step)
        if (!(i > A8 && i < A5 && n_ > 58)) road({avX(i), stZ(n_) + ST_P * .5f}, AV_NAME[i], avHW(i), -PI / 2, .04f);
    for (int n_ = 56; n_ > 35; n_ -= step) {
      vec2 at{bwayX(stZ(n_) + 38), stZ(n_) + 38}, q = eye.to(at);
      if (room(q.x - 12, q.y - 34, 24, 68, false)) road(at, "BROADWAY", BWAY_HW, atan2f(BWAY_D.y, BWAY_D.x), .05f);
    }
    int each = k > .8f ? 2 : k > .42f ? 4 : 6;
    bool all = k > .30f;
    for (int n_ = ST_HI - 1; n_ > ST_LO; n_--) {
      bool wide = stHW(n_) > 7;
      if (!all && !wide && n_ % 5) continue;
      for (int i = n_ % 2; i < AV_N - 1; i += each)
        if (!(n_ >= 59 && i >= A8 && i < A5) && !(n_ == 47 && i == A10))
          road({avX(i) + AV_P * .5f, stZ(n_)}, fmt(k > .5f ? "%s %d ST" : "%s%d", i < A5 ? "W" : "E", n_), stHW(n_), 0, .02f);
    }
    for (int i = 0; i < 3; i++)
      for (float z : {-1010.f, -350.f, 300.f}) road({NJ_AV[i], z}, NJ_AV_NAME[i], NJ_HW, -PI / 2, .04f);
    for (auto &r : gMap.road)
      if (r.kind == RK_JERSEY && k > .55f && fabsf(r.p[0].z - r.p.back().z) < 1) road({(r.p[0].x + r.p.back().x) * .5f, r.p[0].z}, r.name, NJ_HW, 0, .02f);
    for (float z : {-600.f, 430.f}) road({RIVER_RD, z}, "RIVER RD", NJ_HW, -PI / 2, .04f);
    for (float z : {-300.f, 600.f}) road({EDR_X, z}, "EAST RIVER DR", EDR_HW, -PI / 2, .04f);
    } else {
      for (auto &d : gTown.district) name(FN_MARK, clampf(24 * sqrtf(k / .3f), 13, 34), d.p, Ink::C(0xffffff, .80f), gTown.text(d.name), 0, .06f, 5);
      const float fs = clampf(14 * sqrtf(k / .45f), 12.5f, 19), hx = W_ * .5f / k + 80, hz = H * .5f / k + 80;
      std::vector<std::pair<std::string, vec2>> said;
      auto along = [&](const std::string &txt, vec2 m, float rot, vec4 c) {
        for (auto &q : said)
          if (q.first == txt && len(q.second - m) * k < 420) return true;
        if (rot > PI / 2) rot -= PI;
        if (rot < -PI / 2) rot += PI;
        const size_t had = used.size();
        name(FN_DIN, fs, m, c, txt, rot, .03f, 1.5f, false, 2.4f);
        if (used.size() == had) return false;
        said.push_back({txt, m});
        return true;
      };
      for (int r_ = 0; r_ < 6; r_++) {  // big roads first; each name again only half a screen further on
        if (k < (r_ < 2 ? .02f : r_ < 3 ? .08f : r_ < 4 ? .16f : .27f)) break;
        for (auto &r : gTown.road) {
          if (r.rank != r_ || !*gTown.text(r.name)) continue;
          if (r.p.size() < 2 || std::max(r.p[0].x, r.p.back().x) < look.x - hx || std::min(r.p[0].x, r.p.back().x) > look.x + hx ||
              std::max(r.p[0].z, r.p.back().z) < look.y - hz || std::min(r.p[0].z, r.p.back().z) > look.y + hz)
            continue;
          if (r.p.size() < 2 || len(r.p.back() - r.p[0]) * k < 26) continue;
          const std::string full = gTown.text(r.name), txt = k < .7f ? brief(full) : full;
          const int n = (int)r.p.size();
          for (int j = 0; j < std::min(n - 1, 7); j++) {  // from the middle outwards until there is room
            const int i = 1 + ((n - 1) / 2 + (j & 1 ? (j + 1) / 2 : -(j / 2)) + (n - 1) * 2) % (n - 1);
            const vec3 A = r.p[i - 1], B = r.p[i], m = (A + B) * .5f;
            if (fabsf(m.x - look.x) > hx || fabsf(m.z - look.y) > hz) continue;
            if (along(txt, {m.x, m.z}, atan2f(B.z - A.z, B.x - A.x), Ink::C(0xffffff, r_ < 4 ? 1.f : .88f))) break;
          }
        }
      }
      if (k >= PATH_ZOOM)
        pathSquares(look, hx, hz, [&](const PathSquare &q) {
          for (auto &m : q.names) {
            if (fabsf(m.at.x - look.x) > hx || fabsf(m.at.y - look.y) > hz || m.length * k < 26) continue;
            if (k < .27f && m.path->name != "THAMES VALLEY PARKWAY") continue;
            along(m.path->name, m.at, m.rot, Ink::C(PATH));
          }
        });
      if (k > 2.2f)  // close enough to tell doors apart
        for (int b = gTown.iz(look.y - hz); b <= gTown.iz(look.y + hz); b++)
          for (int a_ = gTown.ix(look.x - hx); a_ <= gTown.ix(look.x + hx); a_++)
            for (auto &h : gTown.get(a_, b).house)
              for (auto &q : h.shop) {
                const vec2 A = h.p[(q.wall + 1) % h.p.size()], B = h.p[q.wall % h.p.size()], at = A + (B - A) * q.x;
                if (fabsf(at.x - look.x) < hx && fabsf(at.y - look.y) < hz) name(FN_BODY, 12, at, Ink::C(0xffe2a8, .95f), gTown.text(q.name), 0, .02f, 1.5f);
              }
    }
    // what is where
    if (gDash.search) {
      vec2 q = eye.to({gDash.searchAt.x, gDash.searchAt.z});
      ink.disc(q.x, q.y, gDash.searchR * k, Ink::C(0xff4b3a, .13f));
      ink.ring(q.x, q.y, gDash.searchR * k, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
    }
    const Blip *hover = nullptr;
    float hd = 13;
    auto show = [&](const Blip &b, float z) {
      vec2 q = eye.to({b.p.x, b.p.z});
      if (q.x < -20 || q.y < -20 || q.x > W_ + 20 || q.y > H + 20) return;
      blip(q.x, q.y, b, t, z);
      float d = len(q - cur);
      if (b.name && d < hd) {
        hd = d;
        hover = &b;
      }
    };
    for (auto &b : fixed)
      if (shown(b)) show(b, (b.icon == BI_GAS || b.icon == BI_HOME || b.icon == BI_BANK) && k < .2f ? 11 : 18);  // more than a hundred of each: small while the whole city is in sight
    for (auto &b : gDash.blips)
      if (shown(b) && b.icon != BI_KNOWN) show(b, 18);
    if (gDash.goalOn && gDash.thenOn) show({gDash.then, 0x6fc3dc, BI_GOAL, true, nullptr}, 21);
    if (gDash.goalOn) show({gDash.goal, 0xffc531, BI_GOAL, true, nullptr}, 21);
    if (gDash.pinOn) {
      vec2 q = eye.to({gDash.pin.x, gDash.pin.z});
      Ink::Fx f;
      f.ol = 2;
      f.drop = 2;
      ink.icon(IC_PIN, q.x, q.y - 13, 30, Ink::C(0xff5fa8), f);
    }
    {
      vec2 q = eye.to({s.pos.x, s.pos.z});
      float u = fmodf(t, 1.4f) / 1.4f;
      ink.ring(q.x, q.y, 8 + 22 * u, 2, Ink::C(0xffffff, 1 - u));
      Ink::Fx f;
      f.ol = 2.4f;
      f.drop = 2;
      ink.icon(IC_ARROW, q.x, q.y, 24, Ink::C(Ink::CAB), f, s.heading + PI / 2);
    }
    // cursor, and what lies under it
    vec2 w = eye.back(cur);
    vec3 w3{w.x, gTown.on ? gTown.lift(w.x, w.y) : w.x < NJ_SHORE ? NJ_Y : 0, w.y};
    for (int i = 0; i < 4; i++) {
      vec2 d{i == 0 ? 1.f : i == 1 ? -1.f : 0.f, i == 2 ? 1.f : i == 3 ? -1.f : 0.f};
      ink.line(cur + d * 7.f, cur + d * 20.f, 4.4f, Ink::C(Ink::NIGHT, .9f));
      ink.line(cur + d * 8.f, cur + d * 19.f, 2, Ink::C(0xffffff));
    }
    if (armed)
      for (int i = 0; i < 9; i++) {
        const float w = TAU * i / 9 + openT * 1.6f, g = .55f + .45f * sinf(openT * 7 + i * 2.4f);
        const vec4 c = Ink::C(i % 3 ? 0xffce6a : 0x9fd2ff, g);
        ink.arc(cur.x, cur.y, 26, 2.2f, w, w + .34f, c);
        ink.disc(cur.x + cosf(w * -1.3f) * (13 + i % 4 * 2.2f), cur.y + sinf(w * -1.3f) * (13 + i % 4 * 2.2f), 1.7f, c);
      }
    if (hover) {
      float hw = ink.width(FN_CAPS, 14, hover->name) + 22, hx = clampf(cur.x + 18, 8, W_ - hw - 8);
      ink.box(hx, cur.y - 38, hw, 25, 5, Ink::C(Ink::CAB));
      ink.text(FN_CAPS, 14, hx + 11, cur.y - 25.5f, Ink::C(Ink::NIGHT), hover->name);
    }
    ink.side(0, 0, 210, H, Ink::C(Ink::NIGHT, .42f), Ink::C(Ink::NIGHT, 0));
    ink.side(W_ - 210, 0, 210, H, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .42f));
    ink.grad(0, 0, W_, 120, Ink::C(Ink::NIGHT, .75f), Ink::C(Ink::NIGHT, 0));
    ink.grad(0, H - 110, W_, 110, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .85f));
    for (auto &q : tags) {  // on top: a dot would be lost under a shop or in the dark at the edge
      blip(q.dot.x, q.dot.y, *q.b, t, 18);
      Ink::Fx f;
      f.ol = 2.4f;
      f.oc = Ink::C(Ink::NIGHT, .95f);
      ink.text(FN_CAPS, 15, q.at.x, q.at.y, Ink::C(q.b->col), q.s, 0, f);
    }
    {
      Ink::Turn tr(ink, 40, 50, -.03f);
      ink.brush(-60, 16, 312, 64, Ink::C(Ink::CAB), .37f, .98f);
      ink.text(FN_STEN, 46, 36, 48, Ink::C(Ink::NIGHT), "THE MAP", -1);
    }
    const char *st = gMap.nameAt(w3);
    std::string here = districtName(districtAt(w3));
    if (*st) here += std::string("   ") + st;
    Ink::Fx sh;
    sh.ol = 1.6f;
    ink.text(FN_BODY, 17, 36, 92, Ink::C(Ink::PAPER), here, -1, sh);
    ink.plate(lx, ly, lw, lh, .84f);
    ink.text(FN_STEN, 19, lx + 16, ly + 22, Ink::C(Ink::CAB), "SHOW ON THE MAP", -1);
    ink.checkRow(lx + 16, ly + 37, lw - 32, 3.4f, .8f);
    float yy = ly + 62;
    ink.icon(IC_ARROW, lx + 27, yy, 18, Ink::C(Ink::CAB));
    ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), "You");
    const int over = rowAt(cur);
    rows.clear();
    rowX = lx;
    for (size_t i = 0; i < leg.size(); i++) {
      yy += 23;
      const int ic = leg[i].first;
      rows.push_back({ic, yy});
      const bool can = Chart::can(ic), on = ic == LINES ? busShown() : !hidden(ic);
      if (can && over == ic) ink.box(lx + 10, yy - 11, lw - 20, 22, 5, Ink::C(0x34313b));
      Ink::Dim dim(ink, on ? 1 : .5f);
      if (ic == LINES) ink.box(lx + 18, yy - 2.5f, 18, 5, 2.5f, Ink::C(lc[i]));
      else if (ic == PATHS) {
        ink.box(lx + 18, yy - 4, 18, 2, 1, Ink::C(PATH));
        for (int j = 0; j < 3; j++) ink.box(lx + 18 + 7 * j, yy + 2, 4, 2, 1, Ink::C(PATH));
      } else blip(lx + 27, yy, {{0, 0, 0}, lc[i], leg[i].first, false, nullptr}, t, 15);
      ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), leg[i].second);
      if (can) {
        ink.box(lx + lw - 42, yy - 6.5f, 26, 13, 6.5f, Ink::C(on ? Ink::CAB : 0x34313b));
        ink.disc(lx + lw - (on ? 22.5f : 35.5f), yy, 4.6f, Ink::C(on ? Ink::NIGHT : Ink::PAPER));
      }
    }
    float x = 28, y = H - 27;
    struct K {
      const char *k, *d;
    };
    for (auto &e :
         {K{"W A S D", "Move"}, K{"Q E", "Zoom"}, K{"T", busShown() ? "Without buses" : "Buses"}, K{"SHIFT T", "Be there"}, K{"ENTER", busShown() ? "Route, stop, or how to get there" : over > 0 ? "On, off" : gDash.pinOn && len(eye.to({gDash.pin.x, gDash.pin.z}) - cur) < 16 ? "Remove pin" : "Set a pin"},
          K{"H", "Live here"}, K{"R", "Find me"}, K{"ROWS", "Switches"}, K{"M", leave}}) {
      if ((*e.k == 'H' && (!gTown.on || busShown() || forSale())) || (!strcmp(e.k, "T") && !busCan())) continue;
      if (!strcmp(e.k, "ROWS") && !pads.on) continue;
      if (!strcmp(e.k, "SHIFT T") && (!leaps || pads.on)) continue;
      x += ink.keys(x, y, e.k, 13) + 8;
      ink.text(FN_BODY, 16, x, y, Ink::C(Ink::PAPER), e.d);
      x += ink.width(FN_BODY, 16, e.d) + 24;
    }
    {
      float m = 200;
      for (float q : {100.f, 50.f, 20.f, 10.f})
        if (m * k > 170) m = q;  // or it runs into the keys on its left
      if (!gTown.on) m *= .9144f;
      const float L = m * k;
      x = W_ - 30 - L;
      ink.line({x, y + 5}, {x + L, y + 5}, 2.2f, Ink::C(Ink::PAPER));
      for (float q : {x, x + L}) ink.line({q, y}, {q, y + 6}, 2.2f, Ink::C(Ink::PAPER));
      ink.text(FN_DIN, 15, x + L * .5f, y - 6, Ink::C(Ink::PAPER), gTown.on ? fmt("%.0f M", m) : fmt("%.0f FT", m / .3048f), 0);
    }
    for (int i = 0; i < 4; i++) quarter(i, i == 1 && at[i].y < ly + lh + 18 ? vec2{lx - 22, at[i].y} : at[i], 15);  // E beside the legend, not on it
    busOver(*this);
    if (flashT < 1.5f) {
      float q = sat(flashT * 9) * sat((1.5f - flashT) * 4);
      ink.text(FN_STEN, 30, W_ * .5f, H - 92, Ink::C(flash == "PIN SET" ? 0xff8cc2 : Ink::PAPER, q), flash, 0, [] {
        Ink::Fx f;
        f.ol = 2.5f;
        f.drop = 2;
        return f;
      }());
    }
    if (a < 1) ink.box(0, 0, W_, H, 0, Ink::C(Ink::NIGHT, 1 - a));
  }
};
static Chart chart;
