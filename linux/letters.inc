// The script word "letters", included by play.inc: every building of the pack with shops in it is made as the game makes it, and each shop is asked whether its name can be read.
// letters=1 also gives every such building a number that is another one as soon as anything on it looks different: compare two versions of the game, or two packs.
//   none     its name is written nowhere on the building, nor on a board on the lawn
//   hidden   written, but something stands before most of it
//   cut      something stands before the upper or the lower edge of the letters
//   over     the letters go beyond the board they stand on
// From the pavement 9, 6 or 4 m before the sign, whichever shows most, eyes at 1.7 m. A shop with several signs has its best one counted.
struct Letters {
  struct Tri {
    vec3 a, u, v;
    vec2 lo, hi;
    bool words;
    int mat = 0, house = 0;
  };
  static bool hit(const Tri &t, vec3 o, vec3 d, float &at) {
    const vec3 p = cross(d, t.v);
    const float e = dot(t.u, p);
    if (fabsf(e) < 1e-9f) return false;
    const vec3 s = o - t.a;
    const float x = dot(s, p) / e;
    if (x < 0 || x > 1) return false;
    const vec3 q = cross(s, t.u);
    const float y = dot(d, q) / e;
    if (y < 0 || x + y > 1) return false;
    at = dot(t.v, q) / e;
    return true;
  }
  struct Seen {
    float shown = 0, edge[2] = {0, 0};
    bool over = false;
    int mat = -1, house = -1;  // of what stands before it, and how far away
    float far_ = 0;
    int rank() const { return shown < .3f ? 3 : edge[0] > .25f || edge[1] > .25f ? 2 : over ? 1 : 0; }
  };
  static Seen look(const std::vector<Tri> &tri, const Kit::Line &l) {
    Seen o = look(tri, l, 9);
    for (float r : {6.f, 4.f})
      if (o.rank() > 1)
        if (const Seen q = look(tri, l, r); q.rank() < o.rank()) o = q;
    return o;
  }
  static Seen look(const std::vector<Tri> &tri, const Kit::Line &l, float r) {
    Seen o;
    const vec3 n = norm(cross(l.r, l.u)), mid = l.a + l.r * .5f + l.u * .5f;
    const vec3 eye{mid.x + n.x * r, gTown.lift(mid.x + n.x * r, mid.z + n.z * r) + 1.7f, mid.z + n.z * r};
    const int N = 9;
    int free_ = 0, off[3] = {}, deep[3] = {};
    float back[3][9];
    for (int k = 0; k < 3; k++)
      for (int i = 0; i < N; i++) {
        const vec3 p = l.a + l.r * ((i + .5f) / N) + l.u * (k == 0 ? .04f : k == 1 ? .5f : .96f), d = eye - p;
        const vec2 lo{std::min(p.x, eye.x), std::min(p.z, eye.z)}, hi{std::max(p.x, eye.x), std::max(p.z, eye.z)};
        bool shut = false;
        float t, b = 9;
        for (auto &q : tri) {
          if (q.words) continue;
          if (!shut && q.lo.x <= hi.x && q.hi.x >= lo.x && q.lo.y <= hi.y && q.hi.y >= lo.y && hit(q, p, d, t) && t > .001f && t < 1) shut = true, o.mat = q.mat, o.house = q.house, o.far_ = t * len(d);
          if (q.lo.x <= p.x + 1 && q.hi.x >= p.x - 1 && q.lo.y <= p.z + 1 && q.hi.y >= p.z - 1 && hit(q, p + n * .001f, n * -1.f, t) && t > 0) b = std::min(b, t);
        }
        free_ += !shut, off[k] += shut, back[k][i] = b;
      }
    for (int k = 0; k < 3; k += 2)
      for (int i = 0; i < N; i++) deep[k] += back[k][i] > back[1][i] + .03f;
    o.shown = (float)free_ / (3 * N), o.edge[0] = (float)off[0] / N, o.edge[1] = (float)off[2] / N;
    o.over = deep[0] > N / 3 || deep[2] > N / 3;
    return o;
  }
  static void run(bool sums) {
    struct Found {
      int kind;
      std::string text;
    };
    std::vector<std::vector<Found>> all((size_t)gTown.nx * gTown.nz);
    std::atomic<int> next{0}, shops{0};
    std::vector<std::thread> work;
    for (int w = 0; w < 6; w++)
      work.emplace_back([&] {
        for (int j; (j = next++) < (int)all.size();) {
          const TownTile &t = gTown.get(j % gTown.nx, j / gTown.nx);
          std::vector<std::unique_ptr<Kit>> made(t.house.size());
          std::vector<std::vector<Kit::Line>> line(t.house.size());
          std::vector<std::vector<Tri>> tri(t.house.size());
          const auto make = [&](size_t i) {
            if (made[i]) return;
            made[i] = std::make_unique<Kit>();
            Kit &k = *made[i];
            Kit::written = &line[i];
            k.townStands(t, (int)i, true);
            Kit::written = nullptr;
            for (auto &l : line[i]) l.a.y += t.house[i].base;
            for (size_t q = 0; q + 2 < k.mesh.i.size(); q += 3) {
              const Vtx &a = k.mesh.v[k.mesh.i[q]], &b = k.mesh.v[k.mesh.i[q + 1]], &c = k.mesh.v[k.mesh.i[q + 2]];
              if (a.lod > 1) continue;
              tri[i].push_back({a.p, b.p - a.p, c.p - a.p, {std::min({a.p.x, b.p.x, c.p.x}), std::min({a.p.z, b.p.z, c.p.z})}, {std::max({a.p.x, b.p.x, c.p.x}), std::max({a.p.z, b.p.z, c.p.z})}, a.m[0] == M_SIGN, a.m[0], (int)i});
            }
          };
          for (size_t i = 0; i < t.house.size(); i++) {
            const TownHouse &h = t.house[i];
            if (h.shop.empty()) continue;
            vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
            for (vec2 p : h.p) lo = {std::min(lo.x, p.x), std::min(lo.y, p.y)}, hi = {std::max(hi.x, p.x), std::max(hi.y, p.y)};
            make(i);
            if (sums) {
              uint32_t f = 2166136261u;
              for (auto &v : made[i]->mesh.v)
                for (float q : {v.p.x, v.p.y, v.p.z, v.uv.x, v.uv.y, (float)v.c[0], (float)v.c[1], (float)v.c[2], (float)v.m[0]}) f = (f ^ (uint32_t)(int)floorf(q * 64)) * 16777619u;
              all[j].push_back({0, fmt("%08x %.0f %.0f %s", f, h.p[0].x, h.p[0].y, gTown.text(h.shop[0].name))});
            }
            std::vector<Tri> near_ = tri[i];
            for (size_t k = 0; k < t.house.size(); k++) {
              bool by = false;
              for (vec2 p : t.house[k].p) by |= p.x > lo.x - 10 && p.x < hi.x + 10 && p.y > lo.y - 10 && p.y < hi.y + 10;
              if (k != i && by) make(k), near_.insert(near_.end(), tri[k].begin(), tri[k].end());
            }
            const int n = (int)h.p.size();
            for (auto &s : h.shop) {
              shops++;
              const vec2 a = h.p[s.wall % n], b = h.p[(s.wall + 1) % n], q = b + (a - b) * s.x;
              const TownLook *f = gTown.front(s.name);
              const std::string name = gTown.text(s.name), say = f && f->has("say") ? f->get("say") : name, more = f ? std::string(f->get("bsay")) + "|" + f->get("awnsay") + "|" + f->get("sub") : "";
              std::map<int, Seen> sign;
              const float reach = std::max(5.f, len(a - b) * s.part() * .5f + 2);
              for (auto &l : line[i]) {
                const vec3 c = l.a + l.r * .5f;
                if (len(l.r) < .05f || len(vec2{c.x, c.z} - q) > (h.kind == TB_CANOPY || h.kind == TB_CIVIC || h.kind == TB_STATION || f ? 40 : reach) || (l.of != name && l.of != say && (l.of.empty() || more.find(l.of) == std::string::npos))) continue;
                const Seen e = look(near_, l);
                Seen &o = sign.emplace(l.no, e).first->second;  // two lines are one sign: the worse of them
                if (e.rank() > o.rank()) o = e;
              }
              int best = 4;
              Seen by;
              for (auto &e : sign)
                if (e.second.rank() < best) best = e.second.rank(), by = e.second;
              if (best == 4)
                for (auto &p : made[i]->props) best = p.kind == PR_LAWNSIGN && (p.tag & 0xffff) == (uint32_t)s.name ? 0 : best;
              if (best) all[j].push_back({best, fmt("%s at %.0f %.0f, kind %d of %d floors%s", name.c_str(), q.x, q.y, h.kind, h.floors, f ? ", a front of its own" : "") + (best > 1 && best < 4 ? fmt(", by %s, material %d, %.2f m before it", by.house == (int)i ? "the house itself" : "the next house", by.mat, by.far_) : "")});
            }
          }
        }
      });
    for (auto &w : work) w.join();
    int n[5] = {};
    static const char *const what[] = {"sum", "over", "cut", "hidden", "none"};
    for (auto &v : all)
      for (auto &f : v) n[f.kind]++, fprintf(stderr, "letters: %s: %s\n", what[f.kind], f.text.c_str());
    fprintf(stderr, "letters: %d shops with a name; without lettering %d, hidden %d, cut %d, beyond the board %d\n", (int)shops, n[4], n[3], n[2], n[1]);
  }
};
