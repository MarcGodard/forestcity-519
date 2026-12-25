// ---- damage to the buildings of a city pack: which walls are broken in, what has come down. Kept by number, so a house stays as it is while its tile is dropped
// and made again. Written by the game, read by the workers that build tiles.
static const float RUBBLE = .24f;  // what is left of a house lies so high on the ground, for wheels and feet: no higher than a car rides up
static inline float cross2(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }
struct Hole {
  int wall, seed;     // wall: from corner wall + 1 to corner wall, as Kit::townWalls runs
  float x, y, w, h;   // middle along the wall, foot above the pavement, size
};
struct Wreck {
  float hurt = 0, at = -9;  // of what it can take; when it was last struck, not leaned on
  bool down = false;
  std::vector<Hole> hole;
};
struct Wrecks {
  std::unordered_map<int, Wreck> all;
  std::set<int> news;  // struck by this player since net.h looked last
  mutable std::mutex mx;
  static const int PER = 4096;  // houses to a tile
  static int id(const TownTile &t, int house) { return (gTown.iz(t.z0 + 1) * gTown.nx + gTown.ix(t.x0 + 1)) * PER + house; }
  static const TownHouse &house(int id) { return gTown.get(id / PER % gTown.nx, id / PER / gTown.nx).house[id % PER]; }
  Wreck of(int id) const {
    std::lock_guard<std::mutex> l(mx);
    const auto i = all.find(id);
    return i == all.end() ? Wreck() : i->second;
  }
  std::vector<vec2> burnt() const {  // roofs over pumps that are down
    std::lock_guard<std::mutex> l(mx);
    std::vector<vec2> o;
    for (auto &[id, k] : all)
      if (const TownHouse *h = k.down ? &house(id) : nullptr; h && h->kind == TB_CANOPY) o.push_back(h->p[0]);
    return o;
  }
  // From another player's game. Holes come from a stranger: only what fits the house stays.
  bool take(int id, const Wreck &w) {
    const TownHouse &h = house(id);
    const int n = (int)h.p.size();
    std::lock_guard<std::mutex> l(mx);
    Wreck &k = all[id];
    k.down |= w.down && strength(id) > 0;
    k.hole.clear();
    for (Hole o : w.hole)
      if (o.wall >= 0 && o.wall < n && o.y >= 0 && o.w > 0 && o.w < 7.1f && o.h > 0 && o.h < 5.6f)
        if (const float L = len(h.p[o.wall] - h.p[(o.wall + 1) % n]); L > 1.6f && fit(h, o, L)) k.hole.push_back(o);
    return k.down || !k.hole.empty();
  }
  bool mend(int id) {
    std::lock_guard<std::mutex> l(mx);
    return all.erase(id) > 0;
  }
  std::vector<int> hurt() const {
    std::lock_guard<std::mutex> l(mx);
    std::vector<int> o;
    for (auto &q : all) o.push_back(q.first);
    return o;
  }
  // Whether upper floors that are a building of their own stand on it: they would stay in the air.
  static bool carries(int id) {
    const auto in = [](const std::vector<vec2> &p, vec2 q) {
      bool o = false;
      for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
        if ((p[i].y > q.y) != (p[j].y > q.y) && q.x < (p[j].x - p[i].x) * (q.y - p[i].y) / (p[j].y - p[i].y) + p[i].x) o = !o;
      return o;
    };
    const auto over = [&](const std::vector<vec2> &a, const std::vector<vec2> &b) {  // a corner of a, drawn in a little, or the middle of a side lies in b
      vec2 c{0, 0};
      for (const vec2 &q : a) c = c + q * (1.f / a.size());
      for (size_t i = 0; i < a.size(); i++)
        if (in(b, a[i] + (c - a[i]) * .08f) || in(b, (a[i] + a[(i + 1) % a.size()]) * .5f + (c - a[i]) * .04f)) return true;
      return false;
    };
    const TownHouse &h = house(id);
    const int x = id / PER % gTown.nx, z = id / PER / gTown.nx;
    for (int b = std::max(0, z - 1); b <= std::min(gTown.nz - 1, z + 1); b++)
      for (int a = std::max(0, x - 1); a <= std::min(gTown.nx - 1, x + 1); a++)
        for (const TownHouse &o : gTown.get(a, b).house)
          if (o.y0 > 1 && o.p.size() > 2 && fabsf(o.p[0].x - h.p[0].x) < 150 && fabsf(o.p[0].y - h.p[0].y) < 150 && (over(h.p, o.p) || over(o.p, h.p))) return true;
    return false;
  }
  // What it takes to bring it down, or 0 for what only loses pieces of its walls.
  static float strength(int id) {
    const TownHouse &h = house(id);
    if (h.y0 > 0) return 0;
    if (h.kind != TB_CANOPY && carries(id)) return 0;
    if (h.kind == TB_CANOPY) return 30;
    if (h.kind == TB_SHED) return 25;
    if (h.kind == TB_HOUSE) return gTown.looks[h.look].has("home") ? 0 : 100;  // one he can buy loses pieces, but stays up
    float a = 0;
    for (size_t i = 0; i < h.p.size(); i++) a += cross2(h.p[i], h.p[(i + 1) % h.p.size()]) * .5f;
    a = fabsf(a);
    return (h.kind == TB_ROW || h.kind == TB_STORE || h.kind == TB_PLANT) && h.H < 11 && a < 700 ? 120 + a * .4f : 0;
  }
  // A blow at p, w wide and hi high from its foot at p.y. Returns whether anything changed; down: it has just fallen.
  bool strike(int id, vec3 p, float w, float hi, float power, bool &down) {
    const TownHouse &h = house(id);
    std::lock_guard<std::mutex> l(mx);
    Wreck &k = all[id];
    if (k.down) return false;
    k.hurt += power;
    if (w > 0) k.at = gTime;
    if (const float s = strength(id); s > 0 && k.hurt >= s) return k.down = down = true;
    if (w <= 0 || h.kind == TB_CANOPY) return false;
    int wall = -1;
    float best = 1.5f, x = 0, L = 0;
    const size_t n = h.p.size();
    for (size_t i = 0; i < n; i++) {
      const vec2 a = h.p[(i + 1) % n], e = h.p[i] - a, q{p.x - a.x, p.z - a.y};
      const float l = len(e);
      if (l < 1.6f) continue;
      const float u = clampf(dot(q, e) / l, 0, l), d = len(q - e * (u / l));
      if (d < best) best = d, wall = (int)i, x = u, L = l;
    }
    if (wall < 0) return false;
    Hole o{wall, (int)(k.hole.size() * 7919 + id), x, std::max(0.f, p.y - h.base - CURB), w, hi};
    for (auto &q : k.hole)  // beside or in an older one: that one grows
      if (q.wall == wall && fabsf(q.x - o.x) < (q.w + o.w) * .42f && o.y < q.y + q.h && q.y < o.y + o.h) {
        const float a = std::min(q.x - q.w * .5f, o.x - o.w * .5f), b = std::max(q.x + q.w * .5f, o.x + o.w * .5f), y = std::min(q.y, o.y), t = std::max(q.y + q.h, o.y + o.h);
        if (b - a > 7 || t - y > 5.5f) return false;
        o.x = (a + b) * .5f, o.w = b - a, o.y = y, o.h = t - y;
        if (!fit(h, o, L) || (o.w < q.w + .15f && o.h < q.h + .15f)) return false;
        o.seed = q.seed;
        q = o;
        return true;
      }
    if (k.hole.size() >= 12 || !fit(h, o, L)) return false;
    k.hole.push_back(o);
    return true;
  }
  static bool fit(const TownHouse &h, Hole &o, float L) {  // keeps off the corners and the eaves
    if (h.y0 > 0 && o.y < h.y0 + .2f) o.y = h.y0 + .2f;
    o.w = std::min(o.w, L - .5f);
    o.x = clampf(o.x, o.w * .5f + .25f, L - o.w * .5f - .25f);
    o.h = std::min(o.h, h.top(o.wall) - .1f - o.y);
    return o.w > .8f && o.h > .7f;
  }
};
static Wrecks gWrecks;
