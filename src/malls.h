// Plans are in the units and orientation of the survey. Everything standing in
// the city, including the furniture, uses ordinary world metres.
#include "mall_bank.inc"

struct Mall {
  enum Hours { SHOP, HALL, NORTH, GAMES, GAMES_DOOR, GAMES_LINK, CINEMA, CINEMA_DOOR, CINEMA_LINK, COFFEE, LIBRARY, BOOKS, BRANCH, SNACK, HOURS };
  struct Door {
    vec2 at;
    float width;
    const char *sign;
    bool freight = false;
    Hours hours = HALL;
  };
  struct Tenant {
    char trade;  // shopLook trades, U home, D department, V vacant, A car, B restaurant, S sports
    const char *name;
    float share = 1;
    Hours hours = SHOP;
    bool display = false;
  };
  static Tenant window(char trade, const char *name, float share = 1) { return {trade, name, share, SHOP, true}; }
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
    int print = 0;
  };
  int seed;  // stable decoration seed, independent of the pack
  struct Footprint { float x, z, w, d; };
  bool quiet = false;
  std::vector<Footprint> footprints;  // main slab first, then the separate anchor roofs
  const char *name;
  vec2 origin;
  float scale, yaw, base, roof;
  mat4 X;
  std::vector<Door> doors;
  std::vector<Bay> bays;
  struct Anchor { vec2 gate; float half, depth; };
  std::vector<Anchor> anchors;  // large stores extend beyond sight of the grille
  bool clearing(vec3 gate, float yaw, vec3 who) const {
    for (auto &a : anchors) {
      vec3 centre = world(a.gate), d = who - centre;
      if (len(gate - centre) > 5.4f || d.y < -1 || d.y > roof) continue;
      vec3 side = yawDir(yaw);
      float back = dot(d, vec3{side.z, 0, -side.x});
      if (fabsf(dot(d, side)) < a.half && back > 0 && back < a.depth) return true;
    }
    return false;
  }
  std::vector<Line> walls, halls, stairs, staffRooms;
  std::vector<Stock> racks;
  struct Sky { vec2 at; float a, b, rise; int type = 0; float turn = 0; };
  std::vector<Sky> lights;
  const Mall *above = nullptr;
  float rise = 0;
  struct Gallery {
    vec2 a, b;  // open stair runs from low to high
    float half;
    enum Kind { WELL, STEPS, PAIR, VOID_ROOM } kind;
    int steps(float height) const { return int(ceilf(height / (kind == PAIR ? .204f : .17f))); }
    static float beltHeight(float left, float tread, float width, float height) {
      return .032f + height * sat((left + .62f * tread) / width);
    }
  };
  std::vector<Gallery> galleries;
  void gallery(vec2 a, vec2 b, float half, Gallery::Kind kind = Gallery::WELL) {
    galleries.push_back({a, b, half, kind});
  }
  static constexpr float beltSpeed = .52f;
  vec3 belt(vec3 atFoot) const {
    if (!above) return {};
    for (auto &g : galleries) {
      if (g.kind != Gallery::PAIR) continue;
      vec3 a = world(g.a), d = world(g.b) - a, q = atFoot - a, u = norm(d);
      float x = dot(q, u), z = dot(q, vec3{-u.z, 0, u.x});
      if (x < -.65f || x > len(d) + .65f || fabsf(z) > g.half ||
          fabsf(q.y - roof * sat(x / len(d))) > .32f) continue;
      return open(HALL) ? u * (z < 0 ? beltSpeed : -beltSpeed) : vec3{};
    }
    return {};
  }
  // Roof surveys are in metres from the plan origin.
  struct Deck { vec2 lo, hi; float rise; unsigned colour; vec2 landing; float direction; bool weathered; float turn = 0; };
  std::vector<Deck> decks;
  std::vector<vec2> units, vents;
  std::vector<Line> ducts;
  vec2 court{}, desk{}, square{};
  Mall(int id, const char *title, vec2 mid, vec2 centre, float metre, float degrees, float land, float top)
      : seed(id), name(title), origin(centre), scale(metre), yaw(degrees * PI / 180), base(land), roof(top), X(mAt({mid.x, CURB + .055f, mid.y}, yaw)) {}
  vec3 at(vec2 pt) const { return xform(X, {(pt.x - origin.x) * scale, 0, (pt.y - origin.y) * scale}); }
  vec3 world(vec2 pt) const { return at(pt) + vec3{0, base, 0}; }
  bool libraryRoom(vec3 p) const {
    if (seed != 50885) return false;
    vec3 d = p - world({70, 21});
    float z = dot(d, xdir(X, {0, 0, 1}));
    return z < 0 && z > -39.5f && fabsf(dot(d, xdir(X, {1, 0, 0}))) < 12;
  }
  bool privateArea(vec3 p) const {
    if (libraryRoom(p) && !open(LIBRARY)) return true;
    // Shoppers use the lobby. Only the seated audience belongs by a screen.
    if (!screens.empty() && cinemaRoom(p)) {
      float z = dot(p - world({995, 549}), xdir(cinemaFrame(), {0, 0, 1}));
      if (z < -50 || (z < -30.5f && z > -45)) return true;
    }
    vec3 d = p - world(origin);
    float x = origin.x + dot(d, xdir(X, {1, 0, 0})) / scale;
    float z = origin.y + dot(d, xdir(X, {0, 0, 1})) / scale;
    if (seed == 37261) {
      if (x > 18 && x < 29 && z < -6 && !open(BOOKS)) return true;
      if (x > 40 && z > 6 && z > 6 + (x - 46) * (17.f / 19) && x < 65 && !open(BRANCH)) return true;
    }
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
  void stock(char trade, vec2 a, vec2 b, float step, float angle = 0, int print = 0) {
    int n = std::max(1, (int)(len(b - a) * scale / step));
    for (int i = 0; i <= n; i++) racks.push_back({a + (b - a) * ((float)i / n), angle, trade, print ? print + 8 * (i % 5) : 0});
  }
  static int panes(float w) { return std::min(6, std::max(0, (int)((w * .5f - 1.44f) / 1.42f))); }
  static float opening(float w) { return std::min(4.7f, w * .5f - .18f - panes(w) * 1.42f); }
#include "mall_tills.inc"
  struct Staff {
    vec2 grill, dock, turn, corridor;
    vec2 security{}, bags[4]{};
    float turnAngle = 0;
  } staff{};
  vec3 courtOffset(vec3 d) const { return xdir(X * mYaw(staff.turnAngle), d); }
  Week hours{"600-1020;600-1260;600-1260;600-1260;600-1260;600-1260;600-1200;"};
  bool open(int which = SHOP, int later = 0) const {  // later: minutes from now
    int date = gEnv.day, now = int(gEnv.hour * 60) + later;
    int before = which == HALL ? 120 : 0, after = which == HALL ? 45 : 0;  // halls outlast shops, or a customer at the till turns intruder on the minute
    if (seed == 37261) {
      int day = Env::weekday(date);
      if (Week::holiday(date)) return false;
      if (which == BOOKS) return day && now >= 600 && now < (day == 6 ? 960 : 1020);
      if (which == BRANCH) return day && day < 6 && now >= 570 && now < 1020;
      before = 0;
    }
    if (seed == 50885) {
      int y, m, d;
      Env::dateOf(date, y, m, d);
      if (Week::holiday(date) || (m == 12 && d == 26)) return false;
      int day = Env::weekday(date);
      bool early = m == 12 && (d == 24 || d == 31);
      if (which == LIBRARY)
        return day >= 2 && now >= 540 && now < (early ? 750 : day == 6 ? 1020 : day == 5 ? 1080 : 1260);
      if (early) return now >= 540 - before && now < 960 + after;
      if (which == HALL && day >= 2 && day <= 4) after = 90;
    }
    if (which == COFFEE) {
      int day = Env::weekday(date);
      return day && open(HALL, later) && now >= (day == 6 ? 540 : 480) && now < (day == 6 ? 1020 : 1080);
    }
    if (seed == 62131) {
      int y, m, d;
      Env::dateOf(date, y, m, d);
      int day = Env::weekday(date);
      if (which == SNACK)
        return now >= 660 && now < (day == 0 ? 960 : day == 6 ? 1140 : 1200) && open(SHOP, later + 60);
      if ((m == 5 && day == 1 && d >= 18 && d <= 24) || (m == 8 && day == 1 && d <= 7))
        return now >= 600 - before && now < 1020 + after;
      if (m == 12 && d == 26) return now >= 480 - before && now < 1260 + after;
      if (Week::holiday(date) || (day == 0 && (m == 3 || m == 4) && Week::holiday(date - 2))) return false;
      if (which == NORTH) return now >= 420 && now < (day ? 1320 : 1260);
      if (y == 2026 && ((m == 11 && d >= 27) || (m == 12 && d <= 24)))
        return now >= (m == 11 && d == 27 ? 480 : day ? 570 : 600) - before && now < (d == 24 ? 1020 : day ? 1260 : 1140) + after;
    }
    if (seed == 15344) {
      int y, m, d;
      Env::dateOf(date, y, m, d);
      int day = Env::weekday(date);
      auto trading = [&](int a, int b) { return now >= a - before && now < b + after; };
      // Matinees through the last late show. Leave time to clear the screens.
      if (which == CINEMA_LINK) return open(HALL, later) && open(CINEMA, later);
      if (which == CINEMA || which == CINEMA_DOOR) return now >= 660 || now < (which == CINEMA ? 45 : 75);
      if (which == GAMES_LINK) return open(HALL, later) && open(GAMES, later);
      if (which == GAMES || which == GAMES_DOOR) {
        // The corner exit outlasts the kitchen. After midnight it is still last night's shift.
        int grace = which == GAMES_DOOR ? 30 : 0;
        if (now < 120) return (day == 6 || day == 0) && now < 60 + grace;
        return now >= (day == 6 || !day ? 660 : 690) && now < (day >= 5 ? 1500 : 1380) + grace;
      }
      if (m == 12 && d == 26) return trading(540, 1290);
      if ((m == 5 && day == 1 && d >= 18 && d <= 24) || (m == 8 && day == 1 && d <= 7)) return trading(600, 1020);
      if (Week::holiday(date) || (!day && (m == 3 || m == 4) && Week::holiday(date - 2))) return false;
      if (y == 2026 && m == 11 && d == 27) return trading(540, 1290);
      if (y == 2026 && m == 12) {
        if (d == 24 || d == 31) return trading(570, 1020);
        if (d >= 21) return trading(day ? 570 : 600, day ? 1260 : 1140);
        return trading(600, day ? 1260 : 1080);
      }
    }
    for (auto &s : hours.on(date))
      if (now >= s[0] - before && now < s[1] + after) return true;
    return false;
  }
  bool marketRoom(vec3 pt) const {
    if (seed != 62131) return false;
    vec3 v = pt - world({331, 394});
    return dot(v, xdir(X, {1, 0, 0})) > 0 && dot(v, xdir(X, {0, 0, 1})) < 0;
  }
  static const Mall &white();
  static const Mall &west();
  static const Mall &cherry();
  static const Mall &citi();
  static const Mall &mason();
  static const Mall &masonUpper();
  mat4 gamesFrame() const { return along({411, 776}, {463, 828}); }
  bool gamesRoom(vec3 pt) const;
  template <class F> static void cabinets(F machine);
  std::vector<Line> descents;  // routes from an upper floor to exits below
  bool hasDescent() const { return !descents.empty(); }
  mat4 cinemaFrame() const { return along({995, 549}, {1024, 578}); }
  bool cinemaRoom(vec3 pt) const;
  struct Screen {
    float left, right;
    bool south;
    float depth() const { return south ? 14.5f : 19.f; }
    float halfWidth() const { return (right - left) * .5f - .57f; }
    bool giant() const { return right - left > 15; }
    float height() const { return halfWidth() * (giant() ? 1.02f : .93f); }
    int rows() const { return south ? 6 : 8; }
    int seats() const { return int((right - left - 3.15f) / .99f); }
    mat4 frame(mat4 f) const { return f * mAt({(left + right) / 2, 0, south ? -45.f : -50.f}, south ? PI : 0); }
    vec3 chair(int i, int j) const {
      return {.99f * (i - (seats() - 1) * .5f), .30f * std::max(0, rows() - 2 - j), -1.41f - 1.76f * j};
    }
  };
  std::vector<Screen> screens;
  static void masonGrade(Town &t);
  static const Mall *nearby(vec2 pt) {
    if (fabsf(pt.x - 2040) < 245 && fabsf(pt.y - 5809) < 245 && gTown.file == "london-on") return &white();
    if (fabsf(pt.x + 2368) < 240 && fabsf(pt.y + 4695) < 240 && gTown.file == "london-on") return &mason();
    if (fabsf(pt.x + 3478) < 205 && fabsf(pt.y - 3927) < 175 && gTown.file == "london-on") return &west();
    if (fabsf(pt.x - 303) < 114 && fabsf(pt.y + 16) < 80 && gTown.file == "london-on") return &citi();
    if (fabsf(pt.x + 2076) < 165 && fabsf(pt.y + 756) < 115 && gTown.file == "london-on") return &cherry();
    return nullptr;
  }
  static bool approach(vec2 pt) {
    auto site = nearby(pt);
    if (site && site->seed == 15344 && MasonBank::garden(pt)) return true;
    if (site && site->seed == 62131) {
      // The east plaza is paved right up to the bank and the patio.
      vec3 d = vec3{pt.x, 0, pt.y} - site->at(site->doors[2].at);
      float out = dot(d, xdir(site->X, {1, 0, 0}));
      float across = dot(d, xdir(site->X, {0, 0, 1}));
      if (out > -2 && out < 25 && across > -19 && across < 36) return true;
      // The south planters replace the old low walls by the steps.
      d = vec3{pt.x, 0, pt.y} - site->at(site->doors[5].at);
      if (dot(flat(d), flat(d)) < 13 * 13) return true;
    }
    for (auto p = site; p; p = p->above)
      for (auto &d : p->doors) {
        vec3 o = p->at(d.at);
        if (len(pt - vec2{o.x, o.z}) < d.width * .5f + (p->rise ? 9 : 4)) return true;
      }
    return false;
  }
  vec4 lighting() const {
    vec3 light = world(court);
    return {light.x, light.z, light.y, open() ? 1.f : open(HALL) ? .46f : .015f};
  }
  static const Mall *building(const TownHouse &h, bool *mainSlab = nullptr) {
    if (h.p.empty()) return nullptr;
    auto m = nearby(h.p.front());
    if (!m) return nullptr;
    vec2 lo = h.p.front(), hi = lo;
    for (auto q : h.p) {
      lo.x = std::min(lo.x, q.x), lo.y = std::min(lo.y, q.y);
      hi.x = std::max(hi.x, q.x), hi.y = std::max(hi.y, q.y);
    }
    for (auto &f : m->footprints) {
      bool main = &f == &m->footprints.front();
      float tolerance = main ? 9.f : 4.f;
      if (len((hi + lo) * .5f - vec2{f.x, f.z}) < tolerance && len(hi - lo - vec2{f.w, f.d}) < tolerance * 2) {
        if (mainSlab) *mainSlab = main;
        return m;
      }
    }
    return nullptr;
  }
  static void level(Town &t) {
    if (t.file != "london-on") return;
    masonGrade(t);
    MasonBank::grade(t);
    // Contours run through White Oaks. Carry the slab to the pavement at its doors.
    const Mall &m = white();
    vec3 u = xdir(m.X, {1, 0, 0}), v = xdir(m.X, {0, 0, 1});
    for (int j = std::max(0, (int)((5580 - t.z0) / Town::G)); j < t.nz * 16 && t.z0 + j * Town::G < 6040; j++)
      for (int i = std::max(0, (int)((1810 - t.x0) / Town::G)); i < t.gx && t.x0 + i * Town::G < 2270; i++) {
        vec3 d{t.x0 + i * Town::G - 2040, 0, t.z0 + j * Town::G - 5809};
        float x = dot(d, u), z = dot(d, v);
        // Level past the kerb of the forecourt at Wellington, 25 m from the door: on a grid of 16 m the slope began under its paving.
        float east = x - 143 - 18 * sat((66 - fabsf(z + 19)) / 20);
        float edge = std::max({-151 - x, east, -166 - z, z - 173, std::min(z - 94, x - 34), std::min(z - 130, x - 9), std::min(z - 105, -115 - x)});
        if (edge > 36) continue;
        // The south drive meets the bottom of the five steps.
        float drop = .67f * sat((36 - len(vec2{x - 18.4f, z - 122})) / 16);
        int k = j * t.gx + i, change = (int)roundf(((m.base - drop) * 100 - t.hill[k]) * sat((36 - edge) / 14));
        t.hill[k] += change, t.deep[k] += change;
      }
    // Keep the covered walks level with the north lot and Viscount Road.
    if (nearby({-3478, 3927})) westGrade(t);
    if (nearby({-2076, -756})) cherryGrade(t);
  }
  static void cherryGrade(Town &t) {
    const Mall &w = cherry();
    for (int j = std::max(0, int((-890 - t.z0) / Town::G)); j < t.nz * 16 && t.z0 + j * Town::G < -625; j++)
      for (int i = std::max(0, int((-2260 - t.x0) / Town::G)); i < t.gx && t.x0 + i * Town::G < -1890; i++) {
        vec3 d{t.x0 + i * Town::G + 2076, 0, t.z0 + j * Town::G + 756};
        float x = dot(d, xdir(w.X, {1, 0, 0})), z = dot(d, xdir(w.X, {0, 0, 1}));
        float edge = std::max({-142 - x, x - 116, z - 46, -43 - z});
        if (edge > 30) continue;
        int k = j * t.gx + i, change = int(roundf((w.base * 100 - t.hill[k]) * sat((30 - edge) / 19)));
        t.hill[k] += change, t.deep[k] += change;
      }
  }
  static void westGrade(Town &t) {
    const Mall &w = west();
    for (int j = std::max(0, int((3760 - t.z0) / Town::G)); j < t.nz * 16 && t.z0 + j * Town::G < 4100; j++)
      for (int i = std::max(0, int((-3680 - t.x0) / Town::G)); i < t.gx && t.x0 + i * Town::G < -3270; i++) {
        vec3 d{t.x0 + i * Town::G + 3478, 0, t.z0 + j * Town::G - 3927};
        float x = dot(d, xdir(w.X, {1, 0, 0})), z = dot(d, xdir(w.X, {0, 0, 1}));
        float edge = std::max({-155 - x, x - 142, z - 96, -5 - z});
        if (edge > 32) continue;
        int k = j * t.gx + i, change = (int)roundf((w.base * 100 - t.hill[k]) * sat((32 - edge) / 20));
        t.hill[k] += change, t.deep[k] += change;
      }
  }
};
#include "mall_white.inc"
#include "mall_mason.inc"
#include "mall_west.inc"
#include "mall_cherry.inc"
#include "mall_citi.inc"
