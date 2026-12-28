// Built on the tile worker. Mark the whole floor once with the way out,
// including aisles between racks. The crowd still steers round people and cars.
struct MallPaths {
  const Mall *mall;
  vec3 o;
  static constexpr float step = .4f;
  static constexpr int N = 1101, outside = -3, wall = -2, isolated = -1;
  std::vector<int16_t> hops, night;
  int house;
  // Clear distance under the roof, in squares of two metres.
  static constexpr int stride = 5, width = (N + stride - 1) / stride;
  std::vector<uint8_t> cover;
  void shelter() {
    cover.assign(width * width, 255);
    for (int z = 0; z < N; z++)
      for (int x = 0; x < N; x++)
        if (hops[z * N + x] == outside) cover[z / stride * width + x / stride] = 0;
    for (auto &r : (mall->above ? mall->above : mall)->stairs) {
      vec3 a = mall->world(r.a), d = mall->world(r.b) - a;
      for (int z = 0; z < width; z++)
        for (int x = 0; x < width; x++) {
          vec3 v = point((z * N + x) * stride) - a;
          if (len(v - d * sat(dot(v, d) / dot(d, d))) < 4.5f) cover[z * width + x] = 0;
        }
    }
    for (int dir : {1, -1})
      for (int j = 0; j < width * width; j++) {
        int i = dir == 1 ? j : width * width - 1 - j;
        if (!cover[i]) continue;  // includes the entire rim
        for (int k : {1, width - 1, width, width + 1})
          cover[i] = (uint8_t)std::min<int>(cover[i], cover[i - dir * k] + 1);
      }
  }
  float shaded(vec3 c, float r, vec3 sun) const {
    float height = o.y + mall->roof + (mall->above ? mall->above->roof : 0) - c.y;
    if (height < r + .3f || c.y < o.y - .5f) return 0;
    int i = cell(c);
    int n = cover[i / N / stride * width + i % N / stride];
    // Even the lowest point must see roof toward the sun.
    return std::max(0.f, (n - 1) * stride * step - r - 1 - (height + r) * len(flat(sun)) / std::max(.05f, sun.y));
  }
  std::vector<Kit::Arcade::Gate> gates;
  std::vector<std::vector<vec2>> slab;
  std::vector<Mall::Line> partitions;
  int cell(vec3 p) const {
    int x = int(roundf((p.x - o.x) / step)) + N / 2, z = int(roundf((p.z - o.z) / step)) + N / 2;
    return x > 0 && x < N - 1 && z > 0 && z < N - 1 ? z * N + x : 0;
  }
  vec3 point(int i) const { return o + vec3{step * (i % N - N / 2), 0, step * (i / N - N / 2)}; }
  bool inside(vec3 p) const { return p.y > o.y - .8f && p.y < o.y + mall->roof - (mall->above ? .025f : .2f) && hops[cell(p)] != outside; }
  MallPaths(const Kit &k, const Kit::Arcade &site) : mall(site.plan), o(mall->world(mall->origin)), hops(N * N, outside), house(site.house), gates(site.gates) {
    auto paint = [&](const Solid &s, bool floor) {
      vec2 e = s.reach();
      float pad = floor ? .01f : .31f;
      int x = int(roundf((s.cx - o.x) / step)) + N / 2, z = int(roundf((s.cz - o.z) / step)) + N / 2;
      int w = int(ceilf((e.x + pad) / step)), h = int(ceilf((e.y + pad) / step));
      for (int j = std::max(1, z - h); j <= std::min(N - 2, z + h); j++)
        for (int i = std::max(1, x - w); i <= std::min(N - 2, x + w); i++) {
          int a = j * N + i;
          if (!floor && hops[a] == outside) continue;
          vec3 p = point(a);
          float u, v;
          if (s.local(p.x, p.z, u, v, pad)) hops[a] = floor ? isolated : wall;
        }
    };
    for (const Solid &s : k.sol)
      if (s.house == site.house && s.t == SOL_POLY && fabsf(s.yb - o.y) < .01f) {
        paint(s, true);
        auto &piece = slab.emplace_back();
        for (int j = 0; j < s.np; j++) piece.push_back(vec2{s.cx, s.cz} + s.pt[j]);
      } else if (s.house == site.house && s.t == SOL_BOX && !s.thin && s.y0 < o.y + .5f && s.yb > o.y + 2) {
        vec2 c{s.cx, s.cz}, d = s.hx > s.hz ? vec2{s.cs, s.sn} * s.hx : vec2{-s.sn, s.cs} * s.hz;
        partitions.push_back({c - d, c + d});
      }
    for (const Solid &s : k.sol)
      if (s.y0 < o.y + 1.75f && s.yb > o.y + .25f && (s.prop < 0 || k.props[s.prop].kind != PR_GRILLE)) paint(s, false);
    shelter();
    // White Oaks funnels night traffic to receiving. Masonville keeps its hall exits too.
    bool dock = mall->seed == 62131;
    auto flood = [&](std::vector<int16_t> &dist, bool service) {
      std::vector<int> queue;
      auto start = [&](vec3 p) {
        int from = cell(p);
        for (int z = -1; z <= 1; z++)
          for (int x = -1; x <= 1; x++) {
            int i = from + N * z + x;
            if (from && dist[i] == isolated) queue.push_back(i), dist[i] = 0;
          }
      };
      for (auto &d : gates)
        if (!service || d.freight || (!dock && d.hours == Mall::HALL) || d.hours == Mall::GAMES_DOOR || d.hours == Mall::CINEMA_DOOR) start(d.p - d.out * .38f);
      if (mall->rise && mall->hasDescent()) {
        vec3 b = mall->world(mall->descent.b);
        start(b + norm(b - mall->world(mall->descent.a)) * .82f);
      }
      for (size_t j = 0; j < queue.size(); j++) {
        int i = queue[j];
        for (int a : {i - 1, i + 1, i - N, i + N})
          if (dist[a] == isolated) dist[a] = dist[i] + 1, queue.push_back(a);
      }
    };
    if ((mall->hasDescent() && mall->seed == 15344) || dock) {
      night = hops;
      for (const Solid &s : k.sol) {
        if (s.prop < 0 || s.y0 >= o.y + 1.75f || s.yb <= o.y + .25f) continue;
        auto &q = k.props[s.prop];
        // Isolate each late venue with its own exit. Store grilles still let people out.
        if (q.kind == PR_GRILLE && (dock || q.tag == Mall::GAMES_LINK || q.tag == Mall::CINEMA_LINK)) paint(s, false);
      }
      hops.swap(night);
      flood(night, true);
    }
    flood(hops, false);
  }
  const std::vector<int16_t> &routes(bool closed) const {
    if (night.empty()) return hops;
    if (closed || (mall->seed == 15344 && (!mall->open() || !mall->open(Mall::GAMES) || !mall->open(Mall::CINEMA)))) return night;
    return hops;
  }
  int aisle(vec3 p, const std::vector<int16_t> &dist) const {
    int k = cell(p);
    if (!k || dist[k] >= 0) return k;
    float best = 4;
    int at = 0;
    for (int z = -4; z <= 4; z++)
      for (int x = -4; x <= 4; x++) {
        int i = k + N * z + x;
        if (i <= 0 || i >= N * N || dist[i] < 0) continue;
        float d = len(flat(point(i) - p));
        if (d < best) at = i, best = d;
      }
    return at;
  }
  static int next(int k, const std::vector<int16_t> &dist) {
    for (int a : {k - 1, k + 1, k - N, k + N})
      if (dist[a] >= 0 && dist[a] < dist[k]) return a;
    return k;
  }
  vec3 escape(vec3 p, bool closed) const {
    // Aim down the open flight until the lobby floor takes over.
    if (mall->hasDescent() && (mall->seed != 15344 || mall->gamesRoom(p))) {
      vec3 a = mall->world(mall->descent.a), b = mall->world(mall->descent.b);
      vec3 u = norm(b - a), d = flat(p - a);
      if (dot(d, u) > -.4f && dot(d, u) < len(b - a) + 1.4f && fabsf(dot(d, vec3{-u.z, 0, u.x})) < (mall->seed == 15344 ? 1.45f : .79f))
        return a - u * 2;
    }
    auto &dist = routes(closed);
    int k = aisle(p, dist);
    if (!k) return p;
    for (int j = 0; j < 5 && dist[k]; j++) k = next(k, dist);
    vec3 aim = point(k);
    if (dist[k] == 0 && len(flat(aim - p)) < 1.2f) {
      for (auto &q : gates)
        if (len(flat(q.p - p)) < 3) return q.p + q.out * 4;
    }
    return aim;
  }
  // Prefer to keep going, with the occasional turn into a shop.
  vec3 stroll(vec3 p, vec3 dir, Rng &r, bool closed, bool customer) const {
    auto &dist = routes(closed);
    vec3 aim = p;
    float best = 0, yaw = atan2f(dir.z, dir.x);
    for (int j = 0; j < 9; j++) {
      vec3 d = yawDir(yaw + (j ? r.r(-PI, PI) : r.r(-.35f, .35f)));
      float stop = r.r(5, 16), t = step;
      while (t < stop && dist[cell(p + d * t)] >= 0) t += step;
      float score = t * (1 + .33f * dot(dir, d));
      vec3 target = p + d * (t - step);
      if (score > best && !(customer && mall->privateArea(target))) best = score, aim = target;
    }
    return aim;
  }
};
