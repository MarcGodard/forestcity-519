// Plans are in the units and orientation of the survey. Everything standing in
// the city, including the furniture, uses ordinary world metres.
struct Mall {
  enum Hours { SHOP, HALL, NORTH };
  struct Door {
    vec2 at;
    float width;
    const char *sign;
    bool freight = false;
    Hours hours = HALL;
  };
  struct Tenant {
    char trade;  // shopLook trades, U home, D department, V vacant
    const char *name;
    float share = 1;
  };
  struct Bay {
    vec2 a, b, left, right;  // front seen from the hall, then the two back corners
    Tenant store;
    bool ends;
  };
  struct Line { vec2 a, b; };
  struct Stock {
    vec2 at;
    float angle;
    char trade;
  };
  int seed;
  const char *name;
  vec2 origin;
  float scale, yaw, base, roof;
  mat4 X;
  std::vector<Door> doors;
  std::vector<Bay> bays;
  std::vector<Line> walls, halls, stairs, staffRooms;
  std::vector<Stock> racks;
  struct Sky { vec2 at; float a, b, rise; int type = 0; float turn = 0; };
  std::vector<Sky> lights;
  const Mall *above = nullptr;
  float rise = 0;
  struct Gallery {
    vec2 a, b;  // open stair runs from low to high
    float half;
    enum Kind { WELL, STEPS, PAIR } kind;
  };
  std::vector<Gallery> galleries;
  void gallery(vec2 a, vec2 b, float half, Gallery::Kind kind = Gallery::WELL) {
    galleries.push_back({a, b, half, kind});
  }
  vec3 belt(vec3 atFoot) const {
    if (!above) return {};
    for (auto &g : galleries) {
      if (g.kind != Gallery::PAIR) continue;
      vec3 a = world(g.a), d = world(g.b) - a, q = atFoot - a, u = norm(d);
      float x = dot(q, u), z = dot(q, vec3{-u.z, 0, u.x});
      if (x < -.65f || x > len(d) + .65f || fabsf(z) > g.half ||
          fabsf(q.y - roof * sat(x / len(d))) > .32f) continue;
      return open(HALL) ? u * (z < 0 ? .52f : -.52f) : vec3{};
    }
    return {};
  }
  // Roof surveys are in metres from the plan origin.
  struct Deck { vec2 lo, hi; float rise; unsigned colour; vec2 landing; float direction; bool weathered; };
  std::vector<Deck> decks;
  std::vector<vec2> units, vents;
  std::vector<Line> ducts;
  vec2 court{}, desk{}, square{};
  Mall(int id, const char *title, vec2 mid, vec2 centre, float metre, float degrees, float land, float top)
      : seed(id), name(title), origin(centre), scale(metre), yaw(degrees * PI / 180), base(land), roof(top), X(mAt({mid.x, CURB + .055f, mid.y}, yaw)) {}
  vec3 at(vec2 pt) const { return xform(X, {(pt.x - origin.x) * scale, 0, (pt.y - origin.y) * scale}); }
  vec3 world(vec2 pt) const { return at(pt) + vec3{0, base, 0}; }
  bool privateArea(vec3 p) const {
    vec3 d = p - world(origin);
    float x = origin.x + dot(d, xdir(X, {1, 0, 0})) / scale;
    float z = origin.y + dot(d, xdir(X, {0, 0, 1})) / scale;
    for (auto &q : staffRooms)
      if (x > q.a.x && x < q.b.x && z > q.a.y && z < q.b.y) return true;
    return false;
  }
  mat4 along(vec2 a, vec2 b) const { return mAt(at(a), yaw + atan2f(b.y - a.y, b.x - a.x)); }
  void row(vec2 a, vec2 b, vec2 left, vec2 right, std::initializer_list<Tenant> shops) {
    float total = 0, f = 0;
    for (auto s : shops) total += s.share;
    for (auto s : shops) {
      float t = f + s.share / total;
      bays.push_back({a + (b - a) * f, a + (b - a) * t, left + (right - left) * f, left + (right - left) * t, s, f == 0});
      f = t;
    }
  }
  void row(vec2 a, vec2 b, float depth, std::initializer_list<Tenant> shops) {
    vec2 d = norm(vec2{b.y - a.y, a.x - b.x}) * depth;
    row(a, b, a + d, b + d, shops);
  }
  void wall(std::initializer_list<vec2> points) {
    for (auto i = points.begin() + 1; i != points.end(); i++) walls.push_back({i[-1], *i});
  }
  void hall(std::initializer_list<vec2> points) {
    for (auto i = points.begin() + 1; i != points.end(); i++) halls.push_back({i[-1], *i});
  }
  void stock(char trade, vec2 a, vec2 b, float step, float angle = 0) {
    int n = std::max(1, (int)(len(b - a) * scale / step));
    for (int i = 0; i <= n; i++) racks.push_back({a + (b - a) * ((float)i / n), angle, trade});
  }
  static int panes(float w) { return std::min(6, std::max(0, (int)((w * .5f - 1.44f) / 1.42f))); }
  static float opening(float w) { return std::min(4.7f, w * .5f - .18f - panes(w) * 1.42f); }
#include "mall_tills.inc"
  struct Staff {
    vec2 grill, dock, turn, corridor;
  } staff{};
  Week hours{"600-1020;600-1260;600-1260;600-1260;600-1260;600-1260;600-1200;"};
  bool open(int which = SHOP, int later = 0) const {  // later: minutes from now
    int date = gEnv.day, now = int(gEnv.hour * 60) + later;
    int before = which == HALL ? 120 : 0, after = which == HALL ? 45 : 0;  // halls outlast shops, or a customer at the till turns intruder on the minute
    if (seed == 62131) {
      int y, m, d;
      Env::dateOf(date, y, m, d);
      int day = Env::weekday(date);
      if ((m == 5 && day == 1 && d >= 18 && d <= 24) || (m == 8 && day == 1 && d <= 7))
        return now >= 600 - before && now < 1020 + after;
      if (m == 12 && d == 26) return now >= 480 - before && now < 1260 + after;
      if (Week::holiday(date) || (day == 0 && (m == 3 || m == 4) && Week::holiday(date - 2))) return false;
      if (which == NORTH) return now >= 420 && now < (day ? 1320 : 1260);
      if (y == 2026 && ((m == 11 && d >= 27) || (m == 12 && d <= 24)))
        return now >= (m == 11 && d == 27 ? 480 : day ? 570 : 600) - before && now < (d == 24 ? 1020 : day ? 1260 : 1140) + after;
    }
    for (auto &s : hours.on(date))
      if (now >= s[0] - before && now < s[1] + after) return true;
    return false;
  }
  static const Mall &white();
  static const Mall &mason();
  static const Mall &masonUpper();
  static void masonGrade(Town &t);
  static const Mall *nearby(vec2 pt) {
    if (fabsf(pt.x - 2040) < 245 && fabsf(pt.y - 5809) < 245 && gTown.file == "london-on") return &white();
    // Masonville: mason() has halls only so far, its solid building stays until the shops are in
    return nullptr;
  }
  static bool approach(vec2 pt) {
    for (auto p = nearby(pt); p; p = p->above)
      for (auto &d : p->doors) {
        vec3 o = p->at(d.at);
        if (len(pt - vec2{o.x, o.z}) < d.width * .5f + 4) return true;
      }
    return false;
  }
  vec4 lighting() const {
    vec3 light = world(court);
    return {light.x, light.z, light.y, open() ? 1.f : open(HALL) ? .46f : .015f};
  }
  static const Mall *building(const TownHouse &h) {
    if ((h.seed == 62131 || h.seed == 15344) && !h.p.empty())
      if (auto m = nearby(h.p[0]); m && m->seed == h.seed) return m;
    return nullptr;
  }
  static void level(Town &t) {
    if (t.file != "london-on") return;
    // Contours run through White Oaks. Carry the slab to the pavement at its doors.
    const Mall &m = white();
    vec3 u = xdir(m.X, {1, 0, 0}), v = xdir(m.X, {0, 0, 1});
    for (int j = std::max(0, (int)((5580 - t.z0) / Town::G)); j < t.nz * 16 && t.z0 + j * Town::G < 6040; j++)
      for (int i = std::max(0, (int)((1810 - t.x0) / Town::G)); i < t.gx && t.x0 + i * Town::G < 2270; i++) {
        vec3 d{t.x0 + i * Town::G - 2040, 0, t.z0 + j * Town::G - 5809};
        float x = dot(d, u), z = dot(d, v);
        float edge = std::max({-151 - x, x - 143, -166 - z, z - 173, std::min(z - 94, x - 34), std::min(z - 130, x - 9), std::min(z - 105, -115 - x)});
        if (edge > 36) continue;
        int k = j * t.gx + i, change = (int)roundf((m.base * 100 - t.hill[k]) * sat((36 - edge) / 14));
        t.hill[k] += change, t.deep[k] += change;
      }
  }
};
#include "mall_white.inc"
#include "mall_mason.inc"
