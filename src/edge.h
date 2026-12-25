// ============================================================================
//  5b. THE EDGE
//     What lies past the last tile of a city pack. The roads run on into empty
//     fields, the land comes apart square by square until only its lines are
//     left, and the lines stop. All of it follows from the place alone: nothing
//     is kept, nothing is told to other players, and whoever turns round sees
//     it become solid again. In the city none of this runs.
//     The land here is in Town (heights, for wheels and feet as well as for
//     the picture), the shader's half in GLSL_COMMON, in metres past the border:
//       170 .. 470  squares, trees and road lose their surface
//       200 .. 640  the sky goes over into the dark
//       560 .. 900  lines grow thin and leave off
//             900   the last line. Nobody drives over it
// ============================================================================
struct EdgeAt {
  static constexpr float GO0 = 170, GO1 = 470, END = 900, LAW = 14;  // LAW: nobody but the player and his guests goes further than this
  static constexpr float RISE = .35f, SIDE = 3.2f;                   // roads lie on a low bank out there; width of its slope
};

// ---- the lie of the land ----
void Town::fringe() {
  const int A = nx * 16, B = nz * 16, P = 2 * (A + B);
  rim.resize(P);
  for (int i = 0; i < P; i++) {
    const float x = i < A ? x0 + i * G : i < A + B ? x1 : i < 2 * A + B ? x1 - (i - A - B) * G : x0, z = i < A ? z0 : i < A + B ? z0 + (i - A) * G : i < 2 * A + B ? z1 : z1 - (i - 2 * A - B) * G;
    rim[i] = grid(hill, x, z);
  }
  for (int pass = 0; pass < 2; pass++) {
    const std::vector<float> r = rim;
    const int R = 16;
    double s = 0;
    for (int k = -R; k <= R; k++) s += r[(k + P) % P];
    for (int i = 0; i < P; i++) {
      rim[i] = (float)(s / (2 * R + 1));
      s += r[(i + R + 1) % P] - r[(i - R + P) % P];
    }
  }
  ways.clear();
  std::map<int, std::vector<std::pair<int, int>>> ends;  // of roads at each junction
  for (int i = 0; i < (int)road.size(); i++) ends[road[i].n0].push_back({i, 0}), ends[road[i].n1].push_back({i, 1});
  struct Start {
    vec2 p, h;
    std::vector<vec2> way;
  };
  std::vector<Start> began;
  for (auto &r : road)
    for (int e = 0; e < 2; e++) {
      const size_t n = r.p.size();
      if (r.rank > 4 || n < 2) continue;
      const vec2 p{r.p[e ? n - 1 : 0].x, r.p[e ? n - 1 : 0].z}, q{r.p[e ? n - 2 : 1].x, r.p[e ? n - 2 : 1].z};
      const float in[4] = {p.x - x0, x1 - p.x, p.y - z0, z1 - p.y};
      const int s = (int)(std::min_element(in, in + 4) - in);
      if (in[s] > 6) continue;
      const vec2 o{s == 0 ? -1.f : s == 1 ? 1.f : 0, s == 2 ? -1.f : s == 3 ? 1.f : 0};
      vec2 h = norm(p - q);
      if (dot(h, o) < .08f) continue;  // runs along the border
      Way w;
      w.hw = r.hw;
      w.rank = r.rank;
      w.back.push_back(p);
      float far_ = 0;
      for (int id = (int)(&r - &road[0]), from = e; far_ < 300;) {
        const TownRoad &q = road[id];
        for (size_t k = 1; k < q.p.size(); k++) {
          const vec3 &v = q.p[from ? q.p.size() - 1 - k : k];
          far_ += len(vec2{v.x, v.z} - w.back.back());
          w.back.push_back({v.x, v.z});
        }
        const vec2 dir = w.back.size() > 1 ? norm(w.back.back() - w.back[w.back.size() - 2]) : vec2{0, 0};
        int next = -1, side = 0;
        float best = .8f;
        for (auto &c : ends[from ? q.n0 : q.n1]) {
          const TownRoad &o = road[c.first];
          if (c.first == id || o.p.size() < 2 || o.rank > r.rank + 1) continue;
          const vec3 a = o.p[c.second ? o.p.size() - 1 : 0], b = o.p[c.second ? o.p.size() - 2 : 1];
          if (const float s = dot(norm(vec2{b.x - a.x, b.z - a.z}), dir); s > best) best = s, next = c.first, side = c.second;
        }
        if (next < 0) break;
        id = next, from = side;
      }
      w.yellow = r.back ? 0 : e ? -1 : 1;
      const Start *with = nullptr;  // the two halves of a highway, and what joins it there, keep beside each other
      for (auto &b : began)
        if (len(b.p - p) < 90 && dot(b.h, h) > .7f) with = &b;
      Start me{p, h, {}};
      vec2 at = p;
      w.p.push_back(at);
      for (int k = 0; k < 220 && outside(at.x, at.y) < EdgeAt::END + 25; k++) {
        if (with && k < (int)with->way.size())
          h = with->way[k];
        else if (k > 1 && dot(h, o) < .8f)
          h = norm(h + o * .03f);  // gently round, away from the city
        me.way.push_back(h);
        at = at + h * 10.f;
        w.p.push_back(at);
      }
      w.lo = w.hi = p;
      for (vec2 q : w.p) w.lo = {std::min(w.lo.x, q.x), std::min(w.lo.y, q.y)}, w.hi = {std::max(w.hi.x, q.x), std::max(w.hi.y, q.y)};
      began.push_back(me);
      ways.push_back(w);
    }
}
// Height at a corner of the ground's grid, which goes on past the border: what the border has there, evened out, and hills that grow with the distance.
float Town::knoll(int a, int b) const {
  const float x = x0 + a * G, z = z0 + b * G, cx = clampf(x, x0, x1), cz = clampf(z, z0, z1), d = len(vec2{x - cx, z - cz}), raw = grid(hill, cx, cz);
  if (d <= 0) return raw;
  const float A = nx * 16.f, B = nz * 16.f, s = z <= z0 ? (cx - x0) / G : x >= x1 ? A + (cz - z0) / G : z >= z1 ? A + B + (x1 - cx) / G : 2 * A + B + (z1 - cz) / G;
  const int i = (int)s, P = (int)rim.size();
  const float even = lerp(rim[i % P], rim[(i + 1) % P], s - i),
              n = .5f + .22f * sinf(x / 74 + 1.3f * sinf(z / 190)) + .20f * sinf(z / 83 + 1.1f * sinf(x / 160 + 2)) + .08f * sinf(x / 31 + z / 37);
  return lerp(raw, even, smooth(0, 260, d)) + n * (10 * smooth(50, 420, d) + 9 * smooth(420, 820, d));
}
float Town::beyond(float x, float z, vec2 *slope) const {
  if (rim.empty()) return grid(hill, x, z, slope);
  const float u = clampf((x - x0) / G, -1e5f, 1e5f), v = clampf((z - z0) / G, -1e5f, 1e5f);
  const int a = (int)floorf(u), b = (int)floorf(v);
  const float s = u - a, t = v - b, h = knoll(a, b), e = knoll(a + 1, b + 1), k = s >= t ? knoll(a + 1, b) : knoll(a, b + 1), dx = s >= t ? k - h : e - k, dz = s >= t ? e - k : k - h;
  if (slope) *slope = vec2{dx, dz} * (1 / G);
  return h + dx * s + dz * t;
}
// How far the surface lies above lift() out there: the kerb's height of the city's lawns runs out, roads climb onto their bank.
float Town::verge(float x, float z, bool *road) const {
  const float d = outside(x, z), g = CURB * (1 - sat(d / G)), r = EdgeAt::RISE * sat(d / 40);
  float up = g;
  *road = false;
  for (auto &w : ways) {
    const float m = w.hw + EdgeAt::SIDE;
    if (x < w.lo.x - m || x > w.hi.x + m || z < w.lo.y - m || z > w.hi.y + m) continue;
    float best = 1e9f;
    for (size_t i = 1; i < w.p.size(); i++) {
      const vec2 a = w.p[i - 1], e = w.p[i] - a, q = vec2{x, z} - a;
      best = std::min(best, len(q - e * clampf(dot(q, e) / std::max(1e-4f, dot(e, e)), 0, 1)));
    }
    best -= w.hw;
    if (best <= 0) {
      *road = true;
      return r;
    }
    if (best < EdgeAt::SIDE) up = std::max(up, lerp(r, g, best / EdgeAt::SIDE));
  }
  return up;
}

// ---- what is drawn and stood on ----
struct Edge {
  static constexpr float T = Town::T, SEE = 1000;
  struct Tree {
    vec3 p;
    float yaw, gone;
    int kind, prop;  // prop: which of its piece
  };
  struct Piece {
    int a, b;
    Tile t;
    std::vector<Tree> tree;
  };
  std::vector<std::unique_ptr<Piece>> piece;
  GpuMesh bulb;
  bool told = false;  // he has been here before
  bool there = false;  // at the last line: what he drove over on the way stands again when he comes back
  void restore(vec3 p = {1e6f, 0, 1e6f}) {  // as World::restore(), but for what is near p
    for (size_t i = piece.size(); i-- > 0;) {
      if (piece[i]->t.dist(p) < 450) continue;
      const Tile &t = piece[i]->t;
      bool any = false;
      for (int k = t.prop0; k < t.prop0 + t.nprop; k++) any |= W.props[k].broken;
      if (!any) continue;
      W.drop(piece[i]->t);
      piece[i] = std::move(piece.back());
      piece.pop_back();
    }
  }

  static void mark(Mesh &m, size_t from, uint8_t k) {  // for the shader: 0 land, 85 road, 170 its paint
    for (size_t i = from; i < m.v.size(); i++) m.v[i].c[3] = k;
  }
  // Fields go on as they are at the border, as if mirrored in it, and turn into plain lots.
  static vec3 colour(float x, float z) {
    const float d = gTown.outside(x, z), mx = x < gTown.x0 ? 2 * gTown.x0 - x : x > gTown.x1 ? 2 * gTown.x1 - x : x, mz = z < gTown.z0 ? 2 * gTown.z0 - z : z > gTown.z1 ? 2 * gTown.z1 - z : z;
    const Finish f = Kit::townGround(gTown.rough(mx, mz));
    const uint32_t h = (uint32_t)(int)floorf(x / 192) * 73856093u ^ (uint32_t)(int)floorf(z / 128) * 19349663u;
    const vec3 grass = Kit::townGround(TC_GRASS).col, lot = (h >> 7) % 3 ? grass : Kit::townGround(TC_FARM).col;
    return lerp(f.mat == M_GRASS ? f.col : grass, lot, smooth(30, 160, d));
  }
  static void land(Kit &k, float X, float Z) {
    MB m = k.mb();
    constexpr float G = Town::G;
    const auto put = [&](float x, float z, bool fine) {
      float up = 0;
      if (fine) {
        const float d = gTown.outside(x, z);
        up = CURB * (1 - sat(d / G));
        for (auto &w : gTown.ways)
          for (size_t i = 1; i < std::min<size_t>(w.p.size(), 12); i++) {
            const vec2 a = w.p[i - 1], e = w.p[i] - a, q = vec2{x, z} - a;
            if (len(q - e * clampf(dot(q, e) / dot(e, e), 0, 1)) < w.hw + 2.8f) up = std::min(up, EdgeAt::RISE * sat(d / 40) - .12f);  // under the road
          }
      }
      m.st = S(colour(x, z), M_GRASS, .95f);
      return m.vert({x, gTown.lift(x, z) + up, z}, gTown.shine(x, z), {x, z});
    };
    for (int b = 0; b < 16; b++)
      for (int a = 0; a < 16; a++) {
        const float x = X + a * G, z = Z + b * G;
        const bool fine = gTown.outside(x + G * .5f, z + G * .5f) < G;
        const int n = fine ? 4 : 1;
        const float s = G / n;
        for (int j = 0; j < n; j++)
          for (int i = 0; i < n; i++) {
            const uint32_t p = put(x + i * s, z + j * s, fine), q = put(x + (i + 1) * s, z + j * s, fine), r = put(x + (i + 1) * s, z + (j + 1) * s, fine), t = put(x + i * s, z + (j + 1) * s, fine);
            m.tri(p, r, q);  // cut as Town::beyond() has it
            m.tri(p, t, r);
          }
      }
    m.st = S(0x5a5038, M_PLAIN, .95f);  // where a river ends: the cut bank under the border
    for (int i = 0; i < 16; i++)
      for (int s = 0; s < 4; s++) {
        const float x = s == 0 ? X : s == 1 ? X + T : X + i * G, z = s == 2 ? Z : s == 3 ? Z + T : Z + i * G, x2 = s < 2 ? x : x + G, z2 = s < 2 ? z + G : z;
        const vec2 out{s == 0 ? -1.f : s == 1 ? 1.f : 0, s == 2 ? -1.f : s == 3 ? 1.f : 0}, c = vec2{(x + x2) * .5f, (z + z2) * .5f} + out;
        if (gTown.past(c.x, c.y)) continue;
        const float y = gTown.lift(x, z) - .13f, y2 = gTown.lift(x2, z2) - .13f;
        m.quad({x, y - 9, z}, {x2, y2 - 9, z2}, {x2, y2, z2}, {x, y, z});
        m.quad({x2, y2 - 9, z2}, {x, y - 9, z}, {x, y, z}, {x2, y2, z2});
      }
  }
  static void roads(Kit &k, float X, float Z) {
    MB m = k.mb();
    const auto here = [&](vec2 p) { return p.x >= X && p.y >= Z && p.x < X + T && p.y < Z + T; };
    for (auto &w : gTown.ways) {
      if (w.hi.x < X || w.lo.x > X + T || w.hi.y < Z || w.lo.y > Z + T) continue;
      const int n = (int)w.p.size();
      const auto side = [&](int i) {
        const vec2 d = norm(w.p[std::min(n - 1, i + 1)] - w.p[std::max(0, i - 1)]);
        return vec2{-d.y, d.x};
      };
      for (int i = 1; i < n; i++) {
        const vec2 p = w.p[i - 1], q = w.p[i], mid = (p + q) * .5f, u = side(i - 1), v = side(i);
        const vec2 at = gTown.past(mid.x, mid.y) ? mid : q;  // the first piece begins a step inside
        if (!here(at)) continue;
        const float yp = EdgeAt::RISE * sat(gTown.outside(p.x, p.y) / 40), yq = EdgeAt::RISE * sat(gTown.outside(q.x, q.y) / 40), s = (i - 1) * 10.f;
        const auto strip = [&](float a, float b, float da, float db, uint8_t kind) {  // between a and b metres to the right of the middle
          const size_t from = k.mesh.v.size();
          const uint32_t o = m.vert({p.x + u.x * a, yp + da, p.y + u.y * a}, {0, 1, 0}, {w.hw - fabsf(a), s});
          m.vert({q.x + v.x * a, yq + da, q.y + v.y * a}, {0, 1, 0}, {w.hw - fabsf(a), s + 10});
          m.vert({q.x + v.x * b, yq + db, q.y + v.y * b}, {0, 1, 0}, {w.hw - fabsf(b), s + 10});
          m.vert({p.x + u.x * b, yp + db, p.y + u.y * b}, {0, 1, 0}, {w.hw - fabsf(b), s});
          m.tri(o, o + 2, o + 1);
          m.tri(o, o + 3, o + 2);
          mark(k.mesh, from, kind);
        };
        m.st = S(0x3c3c40, M_ASPHALT, .9f);
        strip(-w.hw, 0, 0, 0, 85);
        strip(0, w.hw, 0, 0, 85);
        m.st = Kit::townGround(TC_GRAVEL);
        strip(-w.hw - 3.7f, -w.hw, -EdgeAt::RISE - .13f, 0, 0);
        strip(w.hw, w.hw + 3.7f, 0, -EdgeAt::RISE - .13f, 0);
        if (w.rank < 2) for (int e : {-1, 1}) {  // painted as its last stretch in the city is
          const float a = e * (w.hw - .41f);
          m.st = S(w.yellow == e ? 0xc49c48 : 0xd8d8d2, M_PAINT, .7f);
          strip(a - .06f, a + .06f, .012f, .012f, 170);
        }
        m.st = S(0xd8d8d2, M_PAINT, .7f);
        if (!w.yellow) {
          m.st = S(0xc49c48, M_PAINT, .7f);
          if (w.rank < 3 || (w.rank == 3 && i % 2)) strip(-.07f, .07f, .012f, .012f, 170);
        }
        else if (i % 2 && w.hw > 3)
          for (int l = 1, ln = std::max(2, (int)roundf(w.hw / 1.95f)); l < ln; l++) {
            const float a = -w.hw + 2 * w.hw * l / ln;
            strip(a - .06f, a + .06f, .012f, .012f, 170);
          }
      }
    }
  }
  // A road that meets the border at a slant ends in the city short of it on one side: asphalt and shoulder over the grass in between.
  static void wedge(Kit &k, float X, float Z) {
    MB m = k.mb();
    for (auto &w : gTown.ways) {
      size_t k_ = 0;
      while (k_ + 1 < w.p.size() && !gTown.past(w.p[k_].x, w.p[k_].y)) k_++;
      if (w.p[k_].x < X || w.p[k_].y < Z || w.p[k_].x >= X + T || w.p[k_].y >= Z + T) continue;  // drawn once, with the first piece out there
      const vec2 p = w.p[0], d = norm(w.p[1] - w.p[0]), u{-d.y, d.x};
      constexpr float C = .8f;
      for (float s = 0; s < 4 * w.hw; s += C)
        for (float a = -w.hw - 2.4f; a < w.hw + 2.4f; a += C) {
          const vec2 q = p + d * (s + C * .5f) + u * (a + C * .5f);
          if (gTown.past(q.x, q.y)) continue;
          if (const TownClass c = gTown.at(q.x, q.y); c == TC_WATER || Town::low(c)) continue;
          m.st = fabsf(a + C * .5f) < w.hw ? S(0x3c3c40, M_ASPHALT, .9f) : Kit::townGround(TC_GRAVEL);
          const auto at = [&](float s, float a) {
            const vec2 v = p + d * s + u * a;
            return vec3{v.x, CURB + .02f, v.y};
          };
          m.quad(at(s, a), at(s, a + C), at(s + C, a + C), at(s + C, a));
        }
    }
  }
  static std::vector<Tree> wood(Kit &k, int a, int b, float X, float Z) {
    std::vector<Tree> o;
    Rng r{(uint32_t)(a * 7919 + 104729) ^ (uint32_t)(b * 6271 + 15485863)};
    const auto plant = [&](float x, float z, int kind) {
      const float d = gTown.outside(x, z);
      if (d < 12 || d > EdgeAt::END - 60 || r.chance(smooth(300, 850, d) * .6f)) return;
      for (auto &w : gTown.ways)
        for (size_t i = 1; i < w.p.size(); i++) {
          const vec2 p = w.p[i - 1], e = w.p[i] - p, q = vec2{x, z} - p;
          if (len(q - e * clampf(dot(q, e) / dot(e, e), 0, 1)) < w.hw + 10) return;
        }
      bool road;
      const vec3 at{x, gTown.lift(x, z) + gTown.verge(x, z, &road), z};
      const float yaw = r.r(0, TAU);
      o.push_back({at, yaw, .06f + .86f * r.r(0, 1), kind, (int)k.props.size()});
      k.prop(kind, at, yaw);
    };
    if (r.chance(.55f)) {  // a row between two fields
      const bool along = r.chance(.5f);
      const float c = r.r(20, T - 20);
      for (float s = r.r(4, 20); s < T; s += r.r(16, 44)) plant(X + (along ? s : c + r.r(-2, 2)), Z + (along ? c + r.r(-2, 2) : s), r.chance(.2f) ? PR_SPRUCE : PR_BIG + r.i(7));
    }
    if (r.chance(.22f)) {  // a few round where a house may have stood
      const float x = X + r.r(50, T - 50), z = Z + r.r(50, T - 50);
      for (int i = 0; i < 6; i++) plant(x + r.r(-26, 26), z + r.r(-26, 26), r.chance(.6f) ? PR_SPRUCE : PR_BIG + r.i(7));
    }
    return o;
  }
  void add(int a, int b) {
    auto q = std::make_unique<Piece>();
    q->a = a, q->b = b;
    Tile &t = q->t;
    t.kind = TK_LAND;
    t.x0 = gTown.x0 + a * T, t.x1 = t.x0 + T, t.z0 = gTown.z0 + b * T, t.z1 = t.z0 + T;
    Kit *k = new Kit;
    const Kit::Mark from = k->mark();
    roads(*k, t.x0, t.z0);
    wedge(*k, t.x0, t.z0);
    k->drape(from);
    const size_t n = k->mesh.v.size();
    land(*k, t.x0, t.z0);
    mark(k->mesh, n, 0);
    q->tree = wood(*k, a, b, t.x0, t.z0);
    k->deadEndsIn(t.x0, t.z0);
    for (auto &o : k->props) {
      bool road;
      o.p.y = gTown.lift(o.p) + gTown.verge(o.p.x, o.p.z, &road);
    }
    W.seat(*k);
    t.cm = cook(k->mesh, 32);
    k->mesh = Mesh();
    t.kit = k;
    W.commit(t);
    piece.push_back(std::move(q));
  }
  // Keeps the land round p there, a piece to a picture. Costs nothing further than SEE from the border.
  void stream(vec3 p, bool all = false) {
    if (!gTown.on) return;
    const float in = std::min({p.x - gTown.x0, gTown.x1 - p.x, p.z - gTown.z0, gTown.z1 - p.z});
    if (in > SEE && piece.empty()) return;
    if (const float d = gTown.outside(p); d > 850 && !there)
      there = true, restore(p);
    else if (d < 600)
      there = false;
    for (size_t i = 0; i < piece.size(); i++)
      if (piece[i]->t.dist(p) > SEE + 200) {
        W.drop(piece[i]->t);
        piece[i] = std::move(piece.back());
        piece.pop_back();
        break;
      }
    for (;;) {
      const int A = (int)floorf((p.x - gTown.x0) / T), B = (int)floorf((p.z - gTown.z0) / T), R = (int)(SEE / T) + 1;
      int a_ = 0, b_ = 0;
      float best = SEE;
      for (int b = B - R; b <= B + R; b++)
        for (int a = A - R; a <= A + R; a++) {
          if (a >= 0 && b >= 0 && a < gTown.nx && b < gTown.nz) continue;
          const float x = gTown.x0 + a * T, z = gTown.z0 + b * T, d = len(vec2{std::max({x - p.x, 0.f, p.x - x - T}), std::max({z - p.z, 0.f, p.z - z - T})});
          if (d >= best || gTown.outside(clampf(clampf(x, gTown.x0, gTown.x1), x, x + T), clampf(clampf(z, gTown.z0, gTown.z1), z, z + T)) > EdgeAt::END) continue;
          bool have = false;
          for (auto &q : piece) have |= q->a == a && q->b == b;
          if (!have) best = d, a_ = a, b_ = b;
        }
      if (best >= SEE) return;
      add(a_, b_);
      if (!all) return;
    }
  }
  void draw(vec3 eye, vec3 fwd) {
    auto &e = R.edge;
    e.wire.clear();
    e.k = {0, 0, 0, 0};
    if (!gTown.on) return;
    const float o = gTown.outside(eye);
    if (o > 0) {
      e.box = {gTown.x0, gTown.z0, gTown.x1, gTown.z1};
      e.k = {smooth(0, 110, o), smooth(200, 640, o), 0, smooth(150, 420, o)};
    }
    for (auto &q : piece) {
      R.statics.push_back(&q->t.mesh);
      W.drawProps(q->t, eye, fwd);
      for (int i = q->t.prop0; i < q->t.prop0 + q->t.nprop; i++) {  // the lamps on the barricades, each by its own clock
        const Prop &o = W.props[i];
        if (o.kind != PR_BARRIER || (o.broken && gTime >= o.brokenAt) || len(o.p - eye) > 500) continue;
        for (float x : {-.95f, .95f}) {
          const float at = o.p.x * .37f + o.p.z * .61f + x * .4f;
          if (fmodf(gTime * 1.1f + at - floorf(at), 1) > .45f) continue;
          if (!bulb.vb) {
            Mesh m;
            MB b(&m);
            b.st = S(0xffa018, M_GLOW, .4f, .95f);
            b.cyl({0, 0, -.052f}, {0, 0, .052f}, .085f, .085f, 10);
            bulb.upload(m);
          }
          const mat4 X = mAt(o.p, o.yaw);
          R.inst(&bulb, X * mTrans({x, 1.70f, 0}));
          if (gEnv.night() > .1f) R.light(xform(X, {x, 1.75f, 0}), vec3{1.5f, .72f, .08f} * gEnv.night(), 9);
        }
      }
      for (auto &t : q->tree) {
        if (const Prop &o = W.props[q->t.prop0 + t.prop]; o.broken && gTime >= o.brokenAt) continue;
        const float L = len(t.p - eye), d = gTown.outside(t.p);
        if (smooth(EdgeAt::GO0, EdgeAt::GO1, d) * e.k.x < t.gone) {
          if (L < 750) R.inst(&W.propMesh[t.kind], mAt(t.p, t.yaw), {1, 1, 1, -1});
        } else
          e.wire.push_back({t.p, PROPS[t.kind].h, t.kind == PR_SPRUCE, .62f * (1 - smooth(560, 880, d)) * expf(-L / 500)});
      }
    }
  }
  // Speed outwards that still lets him stop at the last line without a jolt.
  static void slow(vec3 p, vec3 &v, float last, float brake, float *left = nullptr) {  // left: what is allowed here
    const float d = gTown.outside(p);
    const vec3 c{clampf(p.x, gTown.x0, gTown.x1), p.y, clampf(p.z, gTown.z0, gTown.z1)};
    vec3 n = d > .01f ? (p - c) / d : vec3{0, 0, 0};
    float room = last - d;
    if (d <= 0) {
      const float in[4] = {p.x - gTown.x0, gTown.x1 - p.x, p.z - gTown.z0, gTown.z1 - p.z};
      const int s = (int)(std::min_element(in, in + 4) - in);
      n = {s == 0 ? -1.f : s == 1 ? 1.f : 0, 0, s == 2 ? -1.f : s == 3 ? 1.f : 0};
      room += in[s];
    }
    const float most = sqrtf(2 * brake * std::max(0.f, room)), out = dot(v, n);
    if (left) *left = most;
    if (out > most) v = vec3{0, v.y, 0} + (flat(v) - n * out) * expf(-1.6f * DT) + n * most;
  }
  // Before the vehicles of this tick move.
  void step() {
    if (!gTown.on) return;
    for (auto &c : cars.v) {
      if (!c.on || c.guest) continue;
      const float d = gTown.outside(c.p);
      const bool his = c.id == hero.veh || c.driver == DR_NONE;
      if (his ? d <= 0 : d <= 0 && (c.driver != DR_COP || std::min({c.p.x - gTown.x0, gTown.x1 - c.p.x, c.p.z - gTown.z0, gTown.z1 - c.p.z}) > 90)) continue;
      if (flies(c.kind) && !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3])) {  // aero() turns them round; a helicopter also flies sideways and backwards
        if (c.kind == VK_HELI) slow(c.p, c.v, EdgeAt::END - 25, 5);
        continue;
      }
      float most;
      slow(c.p, c.v, his ? EdgeAt::END - 4 : EdgeAt::LAW, his ? 4.5f : 6.5f, &most);
      const vec3 n{c.p.x - clampf(c.p.x, gTown.x0, gTown.x1), 0, c.p.z - clampf(c.p.z, gTown.z0, gTown.z1)};
      if (dot(c.fwd(), n) * c.in.thr > 0) c.in.thr *= sat(most / 9 - .1f);
    }
    if (police.heli.on && !police.heli.down) slow(police.heli.p, police.heli.v, 40, 5);
    if (hero.mode == PM_BOARD && gTown.outside(sk8.pos) > 0) slow(sk8.pos, sk8.vel, EdgeAt::END - 3, 3);
    if (!told && gTown.outside(hero.p) > 330) {
      told = true;
      gDash.hint(fmt("This is as far as %s goes.", gTown.name.substr(0, gTown.name.find(',')).c_str()), 7);
    }
  }
};
static Edge edge;
// On foot: not over the last line, and officers not far out of the city. from: where he was
static void holdEdge(vec3 &p, vec3 from, float last) {
  const float d = gTown.outside(p), most = std::max(last, gTown.outside(from));
  if (d <= most) return;
  const float cx = clampf(p.x, gTown.x0, gTown.x1), cz = clampf(p.z, gTown.z0, gTown.z1);
  p.x = cx + (p.x - cx) * (most / d);
  p.z = cz + (p.z - cz) * (most / d);
}
