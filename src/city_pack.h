// ============================================================================
//  4a. CITY PACKS
//     A real city from cities/<name>.city, made by tools/city_bake.py out of
//     OpenStreetMap. Without one the built-in New York is used: gTown.on says
//     which. Whatever asks the map for land, water or districts asks here first.
//     Nothing below knows any particular city.
// ============================================================================
#include <dirent.h>
#include <zlib.h>
#undef FAR  // zlib leaves it behind

static const float CURB = .14f;
enum TownClass : uint8_t { TC_ROAD, TC_WALK, TC_GRASS, TC_LOT, TC_WATER, TC_WOOD, TC_FARM, TC_SAND, TC_YARD, TC_PITCH, TC_DECK, TC_PATH, TC_PAVED, TC_APRON, TC_GRAVEL, TC_BANK, TC_SETT, TC_SOFFIT, TC_HARD, TC_N };  // soffit: underside of a deck, only to look at. hard: shoulder of a highway, not in the pack, see highway.h
enum TownBuilding { TB_HOUSE, TB_SHED, TB_ROW, TB_OFFICE, TB_FLATS, TB_STORE, TB_PLANT, TB_CIVIC, TB_CHURCH, TB_CANOPY, TB_GLASS, TB_PARKADE, TB_STATION, TB_POLICE };

// Past the border, metres from it: see edge.h.
struct EdgeAt {
  static constexpr float GO0 = 370, GO1 = 670, END = 1100, LAW = 14;  // LAW: nobody but the player and his guests goes further than this
  static constexpr float RISE = .35f, SIDE = 3.2f;                   // roads lie on a low bank out there; width of its slope
};

struct TownRoad {
  int name, rank, fwd, back, flags;
  float hw, mid, spd;  // mid: metres between the two directions, a lane to turn from; below 0: a median with kerbs
  int n0, n1;
  bool low = false;   // passes a bridge that a truck does not fit under
  bool dips = false;  // goes down into a cut, see underpass.h
  bool atop = false;  // crosses one on its lid, or on a bridge that begins on top of a wall
  bool twin = false;  // one way, and the other way is another road right beside it on the left
  bool yellow = false;  // painted so on its left: twin, and what runs on from it
  std::vector<vec3> p;  // y: above the ground, see Town::up()
  // What a direction (0 with p, 1 against it) has lanes for besides going on, where OpenStreetMap says so: how many from the left, from the right, and is the
  // one in the middle its own to turn left from? All 0: not known.
  uint8_t left[2] = {0, 0}, right[2] = {0, 0};
  bool bay[2] = {false, false};
  int leftBranch = -1;  // a separate left turn across the median
  bool channel = false;
  struct Bike {
    float w = 0, gap = 0;  // of the lane, and of what lies between it and the cars
    int kind = 0;          // 0 none, 1 a white line, 2 a painted buffer, 3 posts
    bool green = false, inside = false;
  } bike[2];  // at the kerb: right and left of p
  std::vector<int16_t> walks[2];  // right and left, in decimetres. The last step lasts to the end.
  float walk(int side, float s) const {
    const auto &w = walks[side];
    if (w.empty()) return hw + (dips ? 1.4f : core() ? 2.5f : 2.55f);
    return .1f * w[std::min((int)w.size() - 1, std::max(0, (int)(s / 5)))];
  }
  // The right turn lane lies outside the bicycle lane.
  bool outside(int d) const { return bike[d].inside; }
  float taken(int side) const { return bike[side].kind ? bike[side].w + bike[side].gap : 0; }
  // Half the width that cars have, as cars() in tools/city_bikes.py. Between two directions the line stays where it is and the narrower side counts for both; on a road one way they have all the rest, and its middle moves.
  float cars() const { return hw - (back ? std::max(taken(0), taken(1)) : (taken(0) + taken(1)) * .5f); }
  std::shared_ptr<const struct TownLine> line;  // where it is painted, see town_lines.h
  std::string arrows[2];                        // on the asphalt where it ends, for those who arrive there that way: a letter for each lane from the left, L T R or B for buses
  uint16_t transit[2] = {};
  bool medianBus = false;
  bool dedicated(int d, size_t i) const {
    const auto &row = arrows[d];
    const size_t n = d ? back : fwd;
    const int extra = bay[d] && row.size() == n + 1 && row.front() == 'L';
    return i < n && row.size() == n + extra && row[i + extra] == 'B';
  }
  bool turnAcrossBus(int d) const {
    const int n = d ? back : fwd;
    return right[d] == 1 && n >= 3 && dedicated(d, n - 2);
  }
  struct Mark {
    float s;  // metres from its start
    int d;    // for those who drive that way, 2: for either
    bool inner;  // beside a median: in the first of his lanes, not between the two directions
  };
  std::vector<Mark> marks;  // single ones to turn left, on the way
  bool bridge() const { return flags & 1; }
  bool tunnel() const { return flags & 2; }
  // Lanes from the middle outwards: width of one, and how far out lane i lies. As in offsets() of tools/city_roads.py.
  float laneW(int n) const { return std::min(3.5f, !back ? 2 * cars() / std::max(1, n) : fwd != back ? (2 * cars() - fabsf(mid) - .5f) / (fwd + back) : (cars() - fabsf(mid) * .5f - .25f) / std::max(1, n)); }
  // With more lanes one way than the other the line between them lies off the middle of the asphalt: so far to the right of those who drive that way. The same for all lanes of a road one way beside a bicycle lane.
  float skew(bool against) const { return !back ? (taken(1) - taken(0)) * .5f : fwd != back ? (back - fwd) * .5f * laneW(fwd) * (against ? -1.f : 1.f) : 0; }
  float lane(int i, int n) const { return back ? fabsf(mid) * .5f + laneW(n) * (i + .5f) + (rank < 5 ? .1f : 0) : laneW(n) * (i - (n - 1) * .5f); }
  bool town() const { return flags & 4; }   // in a built-up area
  bool core() const { return flags & 8; }   // down town
  bool plain() const { return flags & 128; }  // too quiet for a yellow line
  bool ring() const { return flags & 16; }  // roundabout
  bool halt(bool end) const { return !ring() && (flags & (end ? 32 : 64)); }  // a stop sign on the approach, never for traffic already circulating
  bool high() const {
    for (auto &q : p)
      if (q.y > .03f) return true;
    return false;
  }
};
// What is known about how something looks: lines "key=value" from the city's file. Keys are listed in kit_landmarks.inc.
struct TownLook {
  std::vector<std::pair<std::string, std::string>> kv;
  vec4 sign{0, 0, 0, 0};  // its lettering in the atlas, painted at start-up
  explicit TownLook(const std::string &s = "") {
    for (size_t a = 0, b; (b = s.find('\n', a)) != std::string::npos; a = b + 1)
      if (const size_t e = s.find('=', a); e < b) kv.push_back({s.substr(a, e - a), s.substr(e + 1, b - e - 1)});
  }
  const char *get(const char *k, const char *usual = "") const {
    for (auto &q : kv)
      if (q.first == k) return q.second.c_str();
    return usual;
  }
  bool has(const char *k) const { return *get(k); }
  bool is(const char *k, const char *v) const { return !strcmp(get(k), v); }
  float num(const char *k, float usual) const { return has(k) ? (float)atof(get(k)) : usual; }
  unsigned ink(const char *k, unsigned usual) const { return has(k) ? (unsigned)strtoul(get(k), nullptr, 16) : usual; }
  std::vector<float> nums(const char *k) const {  // "1,2 3;4": any number of them
    std::vector<float> o;
    for (const char *p = get(k); *p;) {
      char *e;
      const float v = strtof(p, &e);
      if (e == p)
        p++;
      else
        o.push_back(v), p = e;
    }
    return o;
  }
};
struct TownThing {  // stands free: a memorial, the trusses of a bridge
  int look;
  vec2 p;
  float yaw, len, hw;
};
enum TownAge { TA_SUBURB, TA_OLD, TA_NEW, TA_POSTWAR };  // about 1970 to 1999, before 1945, since 2000, 1945 to 1970
struct TownHouse {
  int kind, floors, seed, main, name, look;
  uint32_t front;
  float H, y0;  // top and foot above the pavement
  float base;   // of the ground it was built on, one height for all of it
  int era;      // TownAge, of anything not a house: that of the houses round it
  bool old() const { return era == TA_OLD; }
  std::vector<vec2> p;
  std::vector<std::vector<uint8_t>> part;
  struct Shop {
    int name, wall;  // wall: from this corner to the next
    float x;         // where along it, 0..1 from its left as seen from the street
    char trade;      // see kit_city.inc; a capital: branch of a chain
    char sells = 0;  // see shopping.h, 0 nothing
    int week = -1;   // its opening hours in Town::weeks, -1: nobody knows
    int nth = -1;    // its place in the list of the tile
    int bay = 0, bays = 0;  // its place among the bays of the wall, x is the middle of it; bays 0: a wall that is not divided
    float share = 0;        // of the wall, where bays are not alike: a described front and its guests
    float part() const { return share > 0 ? share : 1.f / std::max(1, bays); }
  };
  std::vector<Shop> shop;  // in order along each wall
  // What tools/city_houses.py knows of a house, for kit_styles.inc. In metres from the left end of its front wall as seen from the street: x along it, z out of it.
  struct Box {
    float x0, x1, z0, z1, eave, rise;
    int form;  // 0 ridge along the front, 1 gable to the street, 2 hipped, 3 flat
  };
  struct Plan {
    int style = 0, year = 0;  // style: from 1 on, 0: nothing is known, as in packs without it
    int gate = 255, door = 255;       // walls of garage and front door
    float gx = 0, gw = 0, dx = 0;     // left end and width of the garage door, middle of the front door, along their walls
    float driveX = 0, driveZ = 0, driveHalf = 0;
    std::vector<Box> box;  // the main one first
  } plan;
  // Height of a wall above the pavement, f of its length from its left as seen from outside: a storey less where a lower part of the house stands behind it.
  float top(int wall, float f = .5f) const {
    if (plan.box.size() < 2 || !plan.style) return H - .4f;
    const size_t n = p.size();
    const vec2 a = p[(main + 1) % n], b = p[main % n], u = norm(b - a), o{-u.y, u.x}, l = p[(wall + 1) % n], e = p[wall % n] - l, in = norm(vec2{e.y, -e.x}), m = l + e * f + in * .35f - a;
    const float x = dot(m, u), z = dot(m, o), by = .1f;
    float t = low();
    for (auto &q : plan.box)
      if (x > q.x0 - by && x < q.x1 + by && z > q.z0 - by && z < q.z1 + by) t = std::max(t, q.eave);
    return t;
  }
  float low() const {  // the lowest eaves: up to there the outline is closed, whatever its parts leave out
    float t = H - .4f;
    for (auto &q : plan.box) t = std::min(t, q.eave);
    return t;
  }
};
struct TownStalls {  // a row on a parking lot: from its corner p at the aisle along u, n places reaching along v
  static constexpr float W = 2.8f, D = 5.5f;
  vec2 p, u, v;
  int n;
  bool blue;    // starts with places for the disabled
  bool yellow;  // its lines
  bool worn;    // repaired asphalt along the aisle
  uint8_t parked;  // if specified, which of the first four places hold cars
};
struct TownLayer {
  TownClass k;
  std::vector<vec2> v;
  std::vector<uint32_t> i;
  std::vector<uint8_t> up;  // height of each corner above the road, 255 a kerb
  bool stone = false;       // TC_HARD: gravel
  std::vector<int16_t> dip;  // cm below grade on banks, depth of the bed on water
};
struct TownTile {
  float x0, z0;
  std::vector<TownLayer> layer;
  std::vector<vec4> edge[5];  // kerbs, upright shores, sides of decks over water, banks under decks, head walls of culverts with the pipe to their left: from (x, y) to (z, w)
  std::vector<vec2> brim;     // of each upright shore how far below the land it ends, at both ends; -.01: a wall the city built, -.02: with a rail
  std::vector<TownHouse> house;
  struct Tree {
    vec2 p;
    uint8_t kind, size;  // kind: 0 to 4 leafy, 5 a high spruce, 6 a young one, 7 a cedar. size: 150 in a street down town
    bool green() const { return kind > 4; }
  };
  std::vector<Tree> tree;
  struct Fence {
    enum { STYLE = 15, WICKET = 16, DOUBLE = 32, OPEN = 64 };
    vec2 a, b;
    uint8_t kind;
  };
  std::vector<Fence> fence;
  // From the city's own maps. known: it has drawn this piece of town, so nothing is to be made up here.
  enum { FX_LAMP, FX_POSTTOP, FX_HYDRANT, FX_POLE, FX_POLELAMP, FX_STOP, FX_YIELD, FX_MAIL, FX_RACK, FX_BENCH, FX_TRASH, FX_PHONE, FX_LAMP2, FX_BOARD, FX_BOARD2, FX_LOTLIGHT, FX_N, FX_SIGN = 16, FX_SIGN_END = 31 };  // from FX_SIGN on: faces of Kit::SignFace, out of tools/city_signs.py
  struct Fixed {
    vec2 p;
    float yaw;
    uint8_t kind;
    int8_t arms = -1;  // older packs infer crossarms from the street
    float poleScale() const { return arms >= 0 && (arms & 4) ? 1.22f : 1.f; }
    bool byRail() const { return arms >= 0 && (arms & 8); }
  };
  struct Wall {
    int kind;
    std::vector<vec2> p;
  };
  enum { FX_BOX = 32, FX_TRANSFORMER = 33, FX_RISER = 34, FX_GUY = 35, FX_ARMS = 36, FX_DROP = 37, FX_EAVE = 38, FX_TOWER, FX_FROM, FX_TO, FX_STATION };  // after signs
  struct Service {
    vec2 pole;
    vec3 wall;
  };
  struct Pylon {
    vec2 p;
    uint8_t tag;  // form and crossarm direction, as in city_grid.py
    int form() const { return tag >> 5; }
    float yaw() const { return (tag & 31) * (PI / 32); }
    bool single() const { return form() == 2 || form() == 4; }
    bool terminal() const { return form() == 3 || form() == 4; }
    float width() const { return terminal() ? 3.1f : form() == 1 ? 3.4f : 5.2f; }
    float lower() const { return terminal() ? 16.f : single() ? 24.f : 25.f; }
  };
  std::vector<Pylon> pylon, station;
  std::vector<std::pair<Pylon, Pylon>> transmission;
  std::vector<Service> service;
  bool known = false, hydro = false, wired = false;
  std::vector<Fixed> fixed;
  std::vector<vec4> wire;  // from pole (x, y) to pole (z, w)
  mutable std::once_flag measuredBanks;
  mutable std::vector<vec3> raisedPoles;
  std::vector<vec4> movedPole;  // old and new foot, so the span in the next tile follows it
  std::vector<Wall> wall;
  std::vector<uint32_t> bin[32 * 32];  // triangles by 8 m cell: layer << 24 | first index / 3
  bool clearOfHouses(vec2 q, float room) const {
    for (auto &h : house) {
      bool in = false;
      for (size_t i = 0, n = h.p.size(); i < n; i++) {
        const vec2 a = h.p[i], b = h.p[(i + 1) % n], e = b - a;
        if ((a.y > q.y) != (b.y > q.y) && q.x < a.x + (q.y - a.y) * e.x / e.y) in = !in;
        if (len(q - a - e * clampf(dot(q - a, e) / std::max(.01f, dot(e, e)), 0, 1)) < room) return false;
      }
      if (in) return false;
    }
    return true;
  }
  // Outlines were rounded one by one, so hairlines lie between neighbours. Whoever stands in one stands on what is next to it: taken for road, a seam in the
  // pavement is a kerb down and up again, and a board rolling along it rattles without end.
  struct Shore {  // metres below the land, on dry ground; metres of water, also under a deck. And how both change
    float dip = 0, bed = 0;
    vec2 slope{0, 0}, fall{0, 0};
  };
  TownClass at(float x, float z, float *up = nullptr, vec3 *n = nullptr, bool *wet = nullptr, Shore *sh = nullptr) const {  // up, n: height and slope of a bank or drive, else untouched. wet: water here, be it under a deck
    int k = hit(x, z, up, n, wet, sh);
    for (float r : {.04f, .09f, .16f})
      for (int i = 0; i < 4 && k == TC_N; i++) k = hit(x + (i == 0 ? r : i == 1 ? -r : 0), z + (i == 2 ? r : i == 3 ? -r : 0), up, n, wet, sh);
    return k == TC_N ? TC_GRASS : (TownClass)k;
  }
  int hit(float x, float z, float *up = nullptr, vec3 *n = nullptr, bool *wet = nullptr, Shore *sh = nullptr) const {
    const int a = (int)((x - x0) / 8), b = (int)((z - z0) / 8);
    if (a < 0 || b < 0 || a > 31 || b > 31) return TC_N;
    int best = TC_N;
    for (uint32_t q : bin[b * 32 + a]) {
      const TownLayer &l = layer[q >> 24];
      const uint32_t *t = &l.i[(q & 0xffffff) * 3];
      const vec2 A = l.v[t[0]], B = l.v[t[1]], C = l.v[t[2]];
      const float u = (B.x - A.x) * (z - A.y) - (B.y - A.y) * (x - A.x), v = (C.x - B.x) * (z - B.y) - (C.y - B.y) * (x - B.x),
                  w = (A.x - C.x) * (z - C.y) - (A.y - C.y) * (x - C.x);
      if (u <= .001f && v <= .001f && w <= .001f && wet && l.k == TC_WATER) *wet = true;
      const float eps = l.up.empty() ? .001f : std::min(.001f, -.001f * (u + v + w));
      const bool in = u <= eps && v <= eps && w <= eps;
      const auto dips = [&](float &y, vec2 &g) {
        const vec2 e = B - A, f = C - A;
        const float d = e.x * f.y - e.y * f.x, a = l.dip[t[0]] * .01f, b = l.dip[t[1]] * .01f - a, c = l.dip[t[2]] * .01f - a;
        if (fabsf(d) < 1e-5f) return void(y = a);
        g = vec2{b * f.y - c * e.y, c * e.x - b * f.x} * (1 / d);
        y = a + g.x * (x - A.x) + g.y * (z - A.y);
      };
      if (in && sh && l.k == TC_WATER && !l.dip.empty()) dips(sh->bed, sh->fall);
      if (in && (best == TC_N || best == TC_WATER)) {  // a deck lies over its water
        best = l.k;
        if (sh) sh->dip = 0, sh->slope = {0, 0};
        if (sh && l.k != TC_WATER && !l.dip.empty()) dips(sh->dip, sh->slope);
        if (!l.up.empty() && up && u + v + w < -1e-5f) {
          const float s = u + v + w, a = l.up[t[0]] * v / s, b = l.up[t[1]] * w / s, c = l.up[t[2]] * u / s;
          *up = sat((a + b + c) / 255) * CURB;
          if (n) {
            const vec3 e = vec3{B.x - A.x, (l.up[t[1]] - l.up[t[0]]) * CURB / 255, B.y - A.y}, f = vec3{C.x - A.x, (l.up[t[2]] - l.up[t[0]]) * CURB / 255, C.y - A.y};
            *n = norm(cross(f, e));
            if (n->y < 0) *n = -*n;
          }
        }
      }
    }
    return best;
  }
};

#include "highway.h"
#include "plaza_shops.h"
// Flight down a bank from the outer edge of a footway. The smooth slope
// the player climbs and the treads on it use the same run and fall.
struct TownFlight {
  static constexpr float half = 1.f;
  float x, z, run, fall;
  vec2 head, along, down;
  TownFlight(const TownThing &q, const TownLook &k)
      : x(k.num("stairx", 0)), z(q.hw + 2.6f), run(k.num("run", 0)), fall(k.num("fall", 0)),
        along{cosf(q.yaw), sinf(q.yaw)}, down{-along.y, along.x} {
    head = q.p + along * x + down * z;
  }
  template<class Depth> void cut(TownTile &t, Depth water) const {
    const vec2 a = head - along * (half + .30f), b = head + along * (half + .30f), d = down * run;
    TownSides::Quad q{{a, b, b + d, a + d}, a, a, false};
    for (vec2 p : q.p) {
      q.lo = {std::min(q.lo.x, p.x), std::min(q.lo.y, p.y)};
      q.hi = {std::max(q.hi.x, p.x), std::max(q.hi.y, p.y)};
    }
    if (q.lo.x < t.x0 || q.lo.y < t.z0 || q.hi.x > t.x0 + TownSides::T || q.hi.y > t.z0 + TownSides::T) return;
    // The clipped riverbank can contain two elevations at the same point
    // where an old approach met the water. Weld these thin wedges to the
    // lower bank before cutting the steps. Keep the water mesh independent.
    std::unordered_map<uint64_t, int16_t> bank;
    for (int pass = 0; pass < 2; pass++)
      for (auto &l : t.layer) {
        if (l.dip.empty() || (l.k != TC_GRASS && l.k != TC_PATH && l.k != TC_WATER)) continue;
        for (size_t i = 0; i < l.v.size(); i++) {
          const vec2 p = l.v[i], local = p - head;
          if (fabsf(dot(local, along)) > 8 || fabsf(dot(local, down)) > run + 14) continue;
          const uint64_t key = (uint64_t)(uint32_t)lrintf(p.x * 64) << 32 | (uint32_t)lrintf(p.y * 64);
          if (l.k == TC_WATER) {
            if (!pass && l.dip[i] == 0) bank[key] = std::max(bank[key], (int16_t)lrintf(100 * (water(p) + CURB)));
          } else if (!pass) bank[key] = std::max(bank[key], l.dip[i]);
          else l.dip[i] = bank[key];
        }
      }
    TownSides::cutQuads(t, {q}, TC_N);
    const int16_t cm = (int16_t)lrintf(100 * fall);
    // At the last riser the original path sloped across the steps. Match
    // the cut edge to the whole width of the landing, including the rails.
    for (auto &l : t.layer) {
      if (l.dip.empty() || (l.k != TC_GRASS && l.k != TC_PATH && l.k != TC_BANK)) continue;
      for (size_t i = 0; i < l.v.size(); ++i) {
        const vec2 r = l.v[i] - head - d;
        if (fabsf(dot(r, along)) <= half + .31f && fabsf(dot(r, down)) < .05f) l.dip[i] = cm;
      }
    }
    t.layer.push_back({TC_PATH, {a, b, b + d, a + d}, {0, 3, 2, 0, 2, 1}, {}, false, {0, 0, cm, cm}});
  }
};
struct Town {
  static constexpr float T = 256;
  using Shop = TownHouse::Shop;
  bool on = false;
  std::string file, name, tag, credit, look;
  float x0 = 0, z0 = 0, x1 = 0, z1 = 0;
  int nx = 0, nz = 0;
  vec3 spawn;
  float spawnYaw = 0;
  std::vector<std::string> str;
  std::vector<Plaza> plazas;
  struct Node {
    vec3 p;
    bool signal;
    bool lines = false;  // its crossings are two lines, no ladder
    bool calm = false;   // a light for people on foot: the road has green three quarters of the time
    vec2 group;
    float cut = 0;
    std::vector<vec3> bulb;
  };
  std::vector<Node> node;
  std::vector<TownRoad> road;
  struct Path {
    int kind;  // 0 bicycle, 1 walking, 2 trail
    std::string name;
    std::vector<vec2> p;
  };
  std::vector<Path> paths;
  struct Ramp {
    vec2 a, b;
    int flags;  // 1 paint, 2 studs, 4 twin lines, 8 tinted ladder
    int ride = 0;  // bicycle crossing, cm right of the ladder
  };
  std::vector<std::vector<Ramp>> ramps;
  void addRamp(const Ramp &q) {
    for (int j = iz(std::min(q.a.y, q.b.y) - 20); j <= iz(std::max(q.a.y, q.b.y) + 20); j++)
      for (int i = ix(std::min(q.a.x, q.b.x) - 20); i <= ix(std::max(q.a.x, q.b.x) + 20); i++) ramps[(size_t)j * nx + i].push_back(q);
  }
  const std::vector<Ramp> &rampsAt(float x, float z) const { return ramps[(size_t)iz(z) * nx + ix(x)]; }
  bool onCrossing(vec2 p, float beyond, bool marked) const {
    for (auto &w : rampsAt(p.x, p.y)) {
      if (marked && !(w.flags & 1)) continue;
      const vec2 u = norm(w.b - w.a);
      const float s = clampf(dot(p - w.a, u), -beyond, len(w.b - w.a) + beyond);
      if (len(p - w.a - u * s) < 1.45f) return true;
    }
    return false;
  }
  struct Place {
    int kind, name;
    vec2 p;
  };
  struct BusLine {
    int name;  // what the bus has over its windshield
    std::vector<Place> stop;
  };
  std::vector<BusLine> line;
  TownSides sides;
  std::vector<TownFlight> flights;
  std::vector<Place> district, poi;  // poi kinds: 1 fuel 2 hospital 3 police 4 school 5 fire station 6 skate park 7 bus stop 8 with a shelter 9 with none 10 plane 11 helicopter 12 church 13 food for the poor
  struct Track {
    bool bridge;
    float room;           // free height below a bridge
    int look;
    std::vector<vec3> p;  // y: above the ground, as of a road
    vec2 lo, hi;
    bool low() const { return bridge && room > 0 && room < 3.2f; }
    vec3 mid() const { return (p[(p.size() - 1) / 2] + p[p.size() / 2]) * .5f; }
  };
  std::vector<Track> rail;
  std::vector<TownLook> looks;
  std::map<int, TownLook> fronts;  // by the name of the shop: what the real front over it looks like, see kit_fronts.inc
  std::vector<TownLook> styles;    // common looks of shop fronts, see kit_ground.inc
  std::vector<TownLook> homely;    // kinds of houses, see kit_styles.inc
  std::vector<TownThing> thing;
  std::vector<TownThing> banners;  // runs of decorated lamp posts
  struct Patio {
    vec2 p, out;
    float depth, width;
  };
  std::vector<Patio> patios;  // ground floor only, where they replace surveyed fences
  std::vector<std::pair<int, int>> barred;  // turns that are not allowed, sorted: from which half of a road to which (road * 2 + direction), see tools/city_turns.py
  bool bars(int from, int to) const { return std::binary_search(barred.begin(), barred.end(), std::make_pair(from, to)); }
  std::vector<Week> weeks;         // opening hours, see hours.h
  struct Tower {
    float h, y0;
    int seed, look;
    vec2 p[4];
  };
  std::vector<Tower> tower;
  std::vector<TownStalls> stalls;
  std::vector<uint8_t> over;              // class of every 8 m square
  static constexpr float G = 16;          // spacing of the two grids, in centimetres: the ground, and how far below it any water lies
  std::vector<int16_t> hill, deep;
  int gx = 0;
  std::vector<std::vector<int>> roadsIn;  // by tile

  struct In {
    const uint8_t *p, *e;
    template <class V>
    V g() {
      V v{};
      if (p + sizeof v <= e) memcpy(&v, p, sizeof v);
      p += sizeof v;
      return v;
    }
    std::string s(size_t n) {
      std::string r((const char *)p, p <= e && n <= size_t(e - p) ? n : 0);
      p += n;
      return r;
    }
    std::string s() { return s(g<uint16_t>()); }
    // n numbers of so many bytes, each as the step from the one before; all their low bytes come first. See steps() in tools/city_bake.py
    template <class F>
    void steps(size_t n, int bytes, F &&put, bool sum = true) {
      if (p <= e && n * bytes <= size_t(e - p))
        for (size_t i = 0, v = 0; i < n; i++) {
          uint32_t d = 0;
          for (int b = 0; b < bytes; b++) d |= (uint32_t)p[i + n * b] << 8 * b;
          v = sum ? (uint32_t)(v + d) : d;
          put(i, (uint32_t)v);
        }
      p += n * bytes;
    }
    std::string text() { return s(g<uint32_t>()); }  // colours, words, fronts: may pass 64 KB
  };
  static std::vector<uint8_t> inflate_(const uint8_t *z, size_t n, size_t raw) {
    std::vector<uint8_t> o(raw);
    uLongf k = (uLongf)raw;
    if (raw && (uncompress(o.data(), &k, z, (uLong)n) != Z_OK || k != raw)) o.clear();
    return o;
  }
  std::vector<uint8_t> all;  // file as it is
  size_t dir = 0;
  mutable std::vector<std::atomic<TownTile *>> tile;
  mutable std::mutex lock[16];

  // Name shown in the menu without loading everything.
  static std::string title(const std::string &path) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return "";
    std::vector<uint8_t> b(16 + 8192);
    b.resize(fread(b.data(), 1, b.size(), f));
    fclose(f);
    if (b.size() < 32 || memcmp(b.data(), "GRDC", 4)) return "";
    uint8_t out[512];
    z_stream z{};
    if (inflateInit(&z) != Z_OK) return "";
    z.next_in = b.data() + 16;
    z.avail_in = (uInt)b.size() - 16;
    z.next_out = out;
    z.avail_out = sizeof out;
    inflate(&z, Z_SYNC_FLUSH);
    inflateEnd(&z);
    In in{out, out + sizeof out - z.avail_out};
    return in.s();
  }
  static std::string folder() {
    char b[4096];
#ifdef PORTED
    const ssize_t n = readlink("/proc/self/exe", b, sizeof b - 1);
    std::string d = n > 0 ? std::string(b, n) : "";
    for (int up = 0; up < 3; up++) {  // beside the program, or above build/dev
      d = d.substr(0, d.rfind('/'));
      if (!access((d + "/cities").c_str(), R_OK)) return d + "/cities";
    }
#elif defined(__APPLE__)
    uint32_t n = sizeof b;
    char r[PATH_MAX];
    if (!_NSGetExecutablePath(b, &n) && realpath(b, r)) {  // beside the program, or in the bundle of Forest City.app
      const std::string d = std::string(r).substr(0, std::string(r).rfind('/'));
      for (const char *s : {"/cities", "/../Resources/cities"})
        if (!access((d + s).c_str(), R_OK)) return d + s;
    }
#endif
    return getcwd(b, sizeof b) ? std::string(b) + "/cities" : "cities";
  }
  static std::vector<std::string> list() {  // files, sorted
    std::vector<std::string> o;
    if (DIR *d = opendir(folder().c_str())) {
      while (dirent *e = readdir(d)) {
        const std::string s = e->d_name;
        if (s.size() > 5 && s.compare(s.size() - 5, 5, ".city") == 0) o.push_back(s.substr(0, s.size() - 5));
      }
      closedir(d);
    }
    std::sort(o.begin(), o.end());
    return o;
  }

  bool load(const std::string &nm) {
    const std::string path = folder() + "/" + nm + ".city";
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    all.resize((size_t)ftell(f));
    rewind(f);
    const bool ok = fread(all.data(), 1, all.size(), f) == all.size();
    fclose(f);
    uint32_t h[4] = {};
    if (ok && all.size() > 16) memcpy(h, all.data(), 16);
    if (memcmp(h, "GRDC", 4) || h[1] != 16 || 16 + (size_t)h[3] > all.size()) {
      fprintf(stderr, "%s is no city this version can read\n", path.c_str());
      return false;
    }
    const std::vector<uint8_t> b = inflate_(all.data() + 16, h[3], h[2]);
    if (b.empty()) return false;
    dir = 16 + h[3];
    In in{b.data(), b.data() + b.size()};
    file = nm;
    gLawn = true;
    name = in.s();
    tag = in.s();
    credit = in.s();
    look = "\n" + in.text();
    paths.clear();
    for (size_t a = 0; (a = look.find("\npath=", a)) != std::string::npos;) {
      size_t e = a;
      do {  // path=kind|name|steps east and south in metres
        const size_t b = e + 6;
        e = look.find('\n', b);
        const std::string s = look.substr(b, e - b);
        const size_t bar = s.find('|', 2);
        if (bar == std::string::npos || s[1] != '|' || s[0] < '0' || s[0] > '2') continue;
        Path path_{s[0] - '0', s.substr(2, bar - 2), {}};
        vec2 p{};
        int dx, dz, n;
        for (const char *q = s.c_str() + bar + 1; sscanf(q, "%d %d%n", &dx, &dz, &n) == 2; q += n) {
          p.x += dx, p.y += dz;
          if (path_.p.empty() || dx || dz) path_.p.push_back(p);
        }
        if (path_.p.size() >= 2) paths.push_back(std::move(path_));
      } while (e != std::string::npos && !look.compare(e, 6, "\npath="));
      look.erase(a, e - a);  // say() searches this text often
    }
    looks.clear();
    for (int n = in.g<uint16_t>(); n > 0; n--) looks.emplace_back(in.s());
    if (looks.empty()) looks.emplace_back();
    thing.resize(in.g<uint16_t>());
    banners.clear();
    flights.clear();
    patios.clear();
    for (auto &q : thing) {
      q.look = in.g<uint16_t>();
      q.p.x = in.g<float>();
      q.p.y = in.g<float>();
      q.yaw = in.g<float>();
      q.len = in.g<float>();
      q.hw = in.g<float>();
      if (q.look >= (int)looks.size()) q.look = 0;
      if (looks[q.look].is("type", "banners")) banners.push_back(q);
      if (const TownLook &k = looks[q.look]; k.is("type", "bowstring") && k.has("stairx") && k.num("run", 0) > 0 && k.num("fall", 0) > 0)
        flights.emplace_back(q, k);
      if (const TownLook &k = looks[q.look]; k.is("type", "patio") && k.num("y", 0) <= 1)
        patios.push_back({q.p, {cosf(q.yaw), sinf(q.yaw)}, k.num("d", 8), k.num("w", 12)});
    }
    in.g<double>();
    in.g<double>();
    x0 = in.g<float>();
    z0 = in.g<float>();
    nx = (int)in.g<uint32_t>();
    nz = (int)in.g<uint32_t>();
    x1 = x0 + nx * T;
    z1 = z0 + nz * T;
    spawn.x = in.g<float>();
    spawn.z = in.g<float>();
    str.resize(in.g<uint32_t>());
    for (auto &s : str) s = in.s();
    fronts.clear();
    styles.clear();
    for (size_t a = 0; (a = look.find("\nstyle=", a)) != std::string::npos; a++) {  // style=name|key=value;key=value;
      const size_t b = look.find('|', a), e = look.find('\n', a + 1);
      if (b >= e) continue;
      std::string v = "name=" + look.substr(a + 7, b - a - 7) + ";" + look.substr(b + 1, e - b - 1) + ";";
      std::replace(v.begin(), v.end(), ';', '\n');
      styles.push_back(TownLook(v));
    }
    weeks.clear();
    for (size_t a = 0; (a = look.find("\nweek=", a)) != std::string::npos; a++) weeks.emplace_back(look.substr(a + 6, look.find('\n', a + 1) - a - 6));
    plazas = Plaza::survey(file, str, looks, thing, weeks);
    barred.clear();
    if (const size_t a = look.find("\nnoturn="); a != std::string::npos) {
      const char *q = look.c_str() + a + 8;
      for (int f = 0, t = 0, n = 0; *q != '\n' && sscanf(q, "%d:%d%n", &f, &t, &n) == 2; q += *q == ' ') barred.push_back({f, t}), q += n;
      std::sort(barred.begin(), barred.end());
    }
    homely.clear();
    for (size_t a = 0; (a = look.find("\nhouse=", a)) != std::string::npos; a++) {  // house=name|key=value;key=value;
      const size_t b = look.find('|', a), e = look.find('\n', a + 1);
      if (b >= e) continue;
      std::string v = "name=" + look.substr(a + 7, b - a - 7) + ";" + look.substr(b + 1, e - b - 1) + ";";
      std::replace(v.begin(), v.end(), ';', '\n');
      homely.push_back(TownLook(v));
    }
    for (size_t a = 0; (a = look.find("\nfront=", a)) != std::string::npos; a++) {  // front=NAME|key=value;key=value;
      const size_t b = look.find('|', a), e = look.find('\n', a + 1);
      if (b >= e) continue;
      const std::string who = look.substr(a + 7, b - a - 7);
      std::string v = look.substr(b + 1, e - b - 1) + ";";
      std::replace(v.begin(), v.end(), ';', '\n');
      for (size_t k = 0; k < str.size(); k++)
        if (str[k] == who) fronts.emplace((int)k, TownLook(v));
    }
    node.clear();
    node.resize(in.g<uint32_t>());
    for (auto &n : node) {
      n.p.x = in.g<float>();
      n.p.y = in.g<float>();
      n.p.z = in.g<float>();
      const int k = in.g<uint8_t>();
      n.signal = k & 1, n.lines = k & 2, n.calm = k & 4;
      n.group.x = in.g<float>();
      n.group.y = in.g<float>();
    }
    // bulb=node metres back from the end [x z ...] round the island or open asphalt
    for (size_t a = 0; (a = look.find("\nbulb=", a)) != std::string::npos;) {
      size_t e = a;
      do {
        const size_t b = e + 6;
        e = look.find('\n', b);
        const std::string s = look.substr(b, e - b);
        int id, n;
        float cut, x, z;
        if (sscanf(s.c_str(), "%d %f%n", &id, &cut, &n) != 2 || id < 0 || id >= (int)node.size() || cut <= 0) continue;
        std::vector<vec3> arc;
        for (const char *q = s.c_str() + n; sscanf(q, "%f %f%n", &x, &z, &n) == 2; q += n) arc.push_back({x, 0, z});
        if (arc.size() >= 3) node[id].cut = cut, node[id].bulb = std::move(arc);
      } while (e != std::string::npos && !look.compare(e, 6, "\nbulb="));
      look.erase(a, e - a);
    }
    ramps.assign((size_t)nx * nz, {});
    for (size_t a = 0; (a = look.find("\nramp=", a)) != std::string::npos;) {
      size_t e = a;
      do {
        const size_t b = e + 6;
        e = look.find('\n', b);
        Ramp q;
        if (sscanf(look.substr(b, e - b).c_str(), "%d %f %f %f %f", &q.flags, &q.a.x, &q.a.y, &q.b.x, &q.b.y) != 5 || len(q.b - q.a) < 2) continue;
        addRamp(q);
      } while (e != std::string::npos && !look.compare(e, 6, "\nramp="));
      look.erase(a, e - a);
    }
    road.clear();
    road.resize(in.g<uint32_t>());
    roadsIn.resize((size_t)nx * nz);
    for (size_t i = 0; i < road.size(); i++) {
      TownRoad &r = road[i];
      r.name = in.g<uint16_t>();
      r.rank = in.g<uint8_t>();
      r.fwd = in.g<uint8_t>();
      r.back = in.g<uint8_t>();
      for (int d : {0, 1}) {  // lanes in the lowest three bits, then those to turn from
        int &n = d ? r.back : r.fwd;
        r.left[d] = n >> 3 & 3, r.right[d] = n >> 5 & 3, r.bay[d] = n >> 7;
        n &= 7;
      }
      r.flags = in.g<uint8_t>();
      r.hw = in.g<float>();
      r.mid = in.g<float>();
      r.spd = in.g<float>();
      r.n0 = (int)in.g<uint32_t>();
      r.n1 = (int)in.g<uint32_t>();
      r.p.resize(in.g<uint16_t>());
      for (auto &q : r.p) {
        q.x = in.g<float>();
        q.y = in.g<float>();
        q.z = in.g<float>();
      }
      for (size_t k = 1; k < r.p.size(); k++)
        for (int a = ix(std::min(r.p[k].x, r.p[k - 1].x) - 12); a <= ix(std::max(r.p[k].x, r.p[k - 1].x) + 12); a++)
          for (int c = iz(std::min(r.p[k].z, r.p[k - 1].z) - 12); c <= iz(std::max(r.p[k].z, r.p[k - 1].z) + 12); c++) {
            auto &v = roadsIn[(size_t)c * nx + a];
            if (v.empty() || v.back() != (int)i) v.push_back((int)i);
          }
    }
    // walk=road side [step distance ...]. No pairs means no pavement on this side.
    for (size_t a = 0; (a = look.find("\nwalk=", a)) != std::string::npos;) {
      size_t e = a;
      do {
        const size_t b = e + 6;
        e = look.find('\n', b);
        const std::string s = look.substr(b, e - b);
        int id, side, step, off, n;
        if (sscanf(s.c_str(), "%d %d%n", &id, &side, &n) != 2 || id < 0 || id >= (int)road.size() || side < 0 || side > 1) continue;
        auto &w = road[id].walks[side];
        w.assign(1, -1);
        for (const char *q = s.c_str() + n; sscanf(q, "%d %d%n", &step, &off, &n) == 2; q += n) {
          if (step < 0 || step > 65535 || off < -1 || off > 32767) break;
          w.resize(step + 1, w.back());
          w.back() = (int16_t)off;
        }
      } while (e != std::string::npos && !look.compare(e, 6, "\nwalk="));
      look.erase(a, e - a);
    }
    for (size_t i = 0; i < road.size(); i++) {
      TownRoad &r = road[i];
      if (r.back || r.ring() || r.p.size() < 2) continue;
      const size_t k = r.p.size() / 2;
      const vec3 m = (r.p[k] + r.p[k - 1]) * .5f, d = norm(flat(r.p[k] - r.p[k - 1])), left{d.z, 0, -d.x};
      for (int j : roadsIn[(size_t)iz(m.z) * nx + ix(m.x)]) {
        const TownRoad &o = road[j];
        if (j == (int)i || o.back || r.twin) continue;
        for (size_t q = 1; q < o.p.size(); q++) {
          const vec3 e = flat(o.p[q] - o.p[q - 1]);
          const float l = len(e), s = l > .01f ? dot(flat(m - o.p[q - 1]), e) / l : -1;
          if (s < 0 || s > l || dot(e, d) > -.94f * l || fabsf(o.p[q].y - m.y) > 1) continue;
          const float w = dot(o.p[q - 1] + e * (s / l) - m, left);
          r.twin |= w > 2 && w < r.hw + o.hw + 3.2f;
        }
      }
    }
    sides.build(road, [&](int n) { return text(n); }, x0, z0, nx, nz);
    district.resize(in.g<uint32_t>());
    for (auto &d : district) {
      d.kind = 0;
      d.name = in.g<uint16_t>();
      d.p.x = in.g<float>();
      d.p.y = in.g<float>();
    }
    poi.resize(in.g<uint32_t>());
    for (auto &d : poi) {
      d.kind = in.g<uint8_t>();
      d.name = in.g<uint16_t>();
      d.p.x = in.g<float>();
      d.p.y = in.g<float>();
    }
    line.clear();
    for (auto &d : poi)
      if (d.kind == 20)
        line.push_back({d.name, {}});
      else if (d.kind == 21 && !line.empty())
        line.back().stop.push_back(d);
    poi.erase(std::remove_if(poi.begin(), poi.end(), [](const Place &d) { return d.kind == 20 || d.kind == 21; }), poi.end());
    rail.resize(in.g<uint32_t>());
    for (auto &r : rail) {
      r.bridge = in.g<uint8_t>() & 1;
      r.room = in.g<float>();
      r.look = in.g<uint16_t>();
      if (r.look >= (int)looks.size()) r.look = 0;
      r.p.resize(in.g<uint16_t>());
      r.lo = {1e9f, 1e9f}, r.hi = {-1e9f, -1e9f};
      for (auto &q : r.p) {
        q.x = in.g<float>(), q.y = in.g<float>(), q.z = in.g<float>();
        r.lo = {std::min(r.lo.x, q.x), std::min(r.lo.y, q.z)}, r.hi = {std::max(r.hi.x, q.x), std::max(r.hi.y, q.z)};
      }
    }
    for (auto &r : rail)
      if (r.low())
        for (int i : roadsIn[(size_t)iz(r.mid().z) * nx + ix(r.mid().x)])
          for (size_t k = 1; k < road[i].p.size(); k++) {
            const vec3 a = flat(road[i].p[k - 1]), e = flat(road[i].p[k]) - a, w = flat(r.mid()) - a;
            road[i].low |= len(w - e * clampf(dot(w, e) / std::max(.01f, dot(e, e)), 0, 1)) < 6;
          }
    cuts.clear();
    for (auto &q : thing)
      if (const TownLook &k = looks[q.look]; k.is("type", "cut")) {
        Underpass u;
        const std::vector<float> l = k.nums("lid"), o = k.nums("over");
        if (l.size() < 2) continue;
        u.look = q.look, u.rail = k.has("bore"), u.fade = k.num("fade", 14), u.R = k.num("half", 7), u.W = u.R + (u.rail ? 0 : Underpass::WALK), u.l0 = l[0], u.l1 = l[1];
        for (size_t i = 0; i + 1 < o.size(); i += 2) u.over.push_back({o[i], o[i + 1]});
        u.make(k.nums("axis"));
        if (u.p.size() > 2) cuts.push_back(std::move(u));
      }
    for (auto &r : road)
      for (auto &c : cuts)
        for (size_t k = 1; k < r.p.size(); k++) {
          const vec3 e = flat(r.p[k] - r.p[k - 1]);
          const float L = std::max(.01f, len(e));
          for (float t = 0; t < L; t += 2)
            if (float a = 0, o = 0; !c.rail && c.find(r.p[k - 1].x + e.x * t / L, r.p[k - 1].z + e.z * t / L, a, o) && c.zone(o) == Underpass::ROAD) {
              vec2 n;
              c.at(a, 0, &n);
              (fabsf(e.x * n.x + e.z * n.y) > .5f * L ? r.atop : r.dips) = true;
            } else if (c.rail && c.l1 <= c.l0 && r.bridge() && r.high() && c.find(r.p[k].x, r.p[k].z, a, o) && fabsf(o) < c.R)
              r.atop = true;
        }
    std::map<int, std::vector<int>> ends;
    for (size_t i = 0; i < road.size(); i++) ends[road[i].n0].push_back((int)i), ends[road[i].n1].push_back((int)i);
    for (bool more = true; more;) {  // and what leads nowhere but there
      more = false;
      for (auto &e : ends)
        if (e.second.size() == 2)
          if (TownRoad &a = road[e.second[0]], &b = road[e.second[1]]; a.low != b.low) a.low = b.low = more = true;
    }
    stalls.resize(in.g<uint32_t>());
    for (auto &q : stalls) {
      q.p.x = in.g<float>();
      q.p.y = in.g<float>();
      const float a = in.g<int16_t>() * 1e-4f;
      const int s = in.g<int8_t>();
      q.n = in.g<uint8_t>();
      q.u = {cosf(a), sinf(a)};
      q.v = s < 0 ? vec2{q.u.y, -q.u.x} : vec2{-q.u.y, q.u.x};
      const int flags = abs(s) - 1;
      q.blue = flags & 1, q.yellow = flags & 2;
      q.worn = flags & 4, q.parked = flags >> 3;
    }
    tower.resize(in.g<uint32_t>());
    for (auto &t : tower) {
      t.h = in.g<float>();
      t.y0 = in.g<float>();
      t.seed = in.g<uint16_t>();
      t.look = in.g<uint16_t>();
      if (t.look >= (int)looks.size()) t.look = 0;
      for (auto &q : t.p) {
        q.x = in.g<float>();
        q.y = in.g<float>();
      }
    }
    gx = nx * 16 + 1;
    const size_t gn = (size_t)gx * (nz * 16 + 1);
    if (in.p + (size_t)nx * nz * 1024 + gn * 4 != in.e) {
      fprintf(stderr, "%s is damaged\n", path.c_str());
      return false;
    }
    over.assign(in.p, in.p + (size_t)nx * nz * 1024);
    in.p += over.size();
    shelf.resize(over.size());
    for (size_t i = 0; i < over.size(); i++) shelf[i] = over[i] >> 7, over[i] &= 127;
    for (auto *g : {&hill, &deep}) {  // each is stored as steps from the row before, and those as steps along the row
      g->resize(gn);
      for (size_t i = 0; i < gn; i++) (*g)[i] = (int16_t)(in.g<int16_t>() + (i % gx ? (*g)[i - 1] : 0));
      for (size_t i = gx; i < gn; i++) (*g)[i] = (int16_t)((*g)[i] + (*g)[i - gx]);
    }
    terrace.on = false;
    level();
    oval.on = false;
    oval.read([&](const std::string &k) {
      const size_t a = look.find("\n" + k + "="), b = a + k.size() + 2;
      return a == std::string::npos ? std::string() : look.substr(b, look.find('\n', b) - b);
    }, [&](float x, float z) { return grid(hill, x, z); });
    for (size_t a; (a = look.find("\noval_")) != std::string::npos;) look.erase(a, look.find('\n', a + 1) - a);  // long, and say() goes through it all
    dug.assign(cuts.empty() ? 0 : gn, 0);
    for (size_t i = 0; i < cuts.size(); i++)
      for (vec2 q : cuts[i].p)
        for (float v = -cuts[i].W - 2; v < cuts[i].W + 6; v += 4)
          for (float u = -cuts[i].W - 2; u < cuts[i].W + 6; u += 4)
            if (!past(q.x + u, q.y + v)) dug[(size_t)((q.y + v - z0) / G) * gx + (size_t)((q.x + u - x0) / G)] = (uint8_t)(i + 1);
    cycle();
    tile = std::vector<std::atomic<TownTile *>>((size_t)nx * nz);
    for (auto &t : tile) t = nullptr;
    paint();
    on = true;
    fringe();
    return true;
  }
  // Bicycle lanes from "bikes=road way kind s0 s1 off w;". way 1: left of the road. kind 4 lies behind the kerb and is no part of the road; 8 more: green.
  void cycle() {
    const size_t at = look.find("\nbikes=");
    if (at == std::string::npos) return;
    const char *q = look.c_str() + at + 7;
    int id, way, kind, n;
    float s0, s1, off, w;
    for (; sscanf(q, "%d %d %d %f %f %f %f;%n", &id, &way, &kind, &s0, &s1, &off, &w, &(n = 0)) == 7 && n; q += n) {
      if (id < 0 || id >= (int)road.size() || (kind & 7) < 1 || (kind & 7) > 3) continue;
      TownRoad::Bike &b = road[id].bike[way & 1];
      b.kind = kind & 7, b.green = kind & 8, b.w = w, b.gap = b.kind == 2 ? .6f : b.kind == 3 ? .5f : 0;
    }
  }
  void level();  // see water.h
  static void slab(TownHouse &h);  // same place
  void paint();  // see town_lines.h
  // ---- past the last tile, see edge.h ----
  struct Way {  // a road that leads out of the city, drawn on from where the pack ends
    std::vector<vec2> p, back;  // back: from the same place into the city, some 300 m
    float hw;
    int rank;
    int yellow;  // where its yellow line is: 0 in the middle, -1 on the left as he drives out, 1 on the right
    vec2 lo, hi;
  };
  std::vector<Way> ways;
  std::vector<float> rim;  // height of the border, smoothed, once round
  bool past(float x, float z) const { return x < x0 || z < z0 || x > x1 || z > z1; }
  float outside(float x, float z) const {  // metres past the border, 0 in the city and where there is no pack
    if (!on || !past(x, z)) return 0;
    const float a = std::max({x0 - x, 0.f, x - x1}), b = std::max({z0 - z, 0.f, z - z1});
    return sqrtf(a * a + b * b);
  }
  float outside(vec3 p) const { return outside(p.x, p.z); }
  void fringe();
  float knoll(int a, int b) const;
  float beyond(float x, float z, vec2 *slope) const;
  float verge(float x, float z, bool *road) const;
  // ---- the lie of the land ----
  // Straight between the corners of the grid, on triangles cut from the north west corner of each square to the south east one. What is drawn is cut along the same
  // lines (drape() in kit_town.inc), so that nobody stands above or below what he sees. Everything a tile is built from is measured from here up.
  float grid(const std::vector<int16_t> &g, float x, float z, vec2 *slope = nullptr) const {
    const float u = clampf((x - x0) / G, 0, gx - 1.001f), v = clampf((z - z0) / G, 0, nz * 16 - .001f);
    const int a = (int)u, b = (int)v;
    const int16_t *q = &g[(size_t)b * gx + a];
    const float s = u - a, t = v - b, h = q[0], e = q[gx + 1], dx = s >= t ? q[1] - h : e - q[gx], dz = s >= t ? e - q[1] : q[gx] - h;
    if (slope) *slope = vec2{dx, dz} * (.01f / G);
    return (h + dx * s + dz * t) * .01f;
  }
  FineLand terrace;
  const FineLand *detail(float x, float z) const {
    if (oval.in(x, z)) return &oval;
    return terrace.in(x, z) ? &terrace : nullptr;
  }
  float land(float x, float z, vec2 *slope = nullptr) const {  // as if no street were dug into it
    if (past(x, z)) return beyond(x, z, slope);
    if (const FineLand *f = detail(x, z)) return f->grid(x, z, slope);
    return grid(hill, x, z, slope);
  }
  Oval oval;  // the speedway, see speedway.h
  std::vector<Underpass> cuts;
  std::vector<uint8_t> dug;  // by square of the grid: which of them, from 1
  const Underpass *cutAt(float x, float z) const {
    if (dug.empty() || !(x >= x0 && z >= z0 && x < x1 && z < z1)) return nullptr;
    const int k = dug[(size_t)((z - z0) / G) * gx + (size_t)((x - x0) / G)];
    return k ? &cuts[k - 1] : nullptr;
  }
  std::vector<uint8_t> shelf;  // by cell of the overview: the ground slopes down to water there
  float dip(float x, float z, vec2 *slope = nullptr) const {  // how far the bank of a creek or a river lies below the land, 0 on the water itself. Not to be asked while a tile is read
    if (!(x >= x0 && z >= z0 && x < x1 && z < z1) || !shelf[(size_t)((z - z0) / 8) * nx * 32 + (size_t)((x - x0) / 8)]) return 0;
    TownTile::Shore s;
    get(ix(x), iz(z)).at(x, z, nullptr, nullptr, nullptr, &s);
    if (slope) *slope = s.slope;
    return s.dip;
  }
  float sunk(float x, float z, vec2 *slope = nullptr) const {
    const Underpass *c = cutAt(x, z);
    if (!c || !c->rail) return c ? c->sunk(x, z, slope) : 0;
    float a, o;
    size_t i;
    if (!c->find(x, z, a, o, &i) || fabsf(o) >= c->R || c->lidded(a)) return 0;
    vec2 g;
    const float k = c->share(a), deep = land(x, z, &g) - c->deep(a), end = c->s.back(), dk = k <= 0 || k >= 1 ? 0 : (a < end * .5f ? 1 : -1) / c->fade;
    if (slope) *slope = g * k + vec2{c->n[i].y, -c->n[i].x} * (deep * dk - (c->d[i + 1] - c->d[i]) / (c->s[i + 1] - c->s[i]) * k);
    return deep * k;
  }
  const Underpass *bore(float x, float z, float *along = nullptr) const {  // the cutting of a railway, also below its lid
    float a, o;
    const Underpass *c = cutAt(x, z);
    if (!c || !c->rail || !c->find(x, z, a, o) || fabsf(o) >= c->R) return nullptr;
    if (along) *along = a;
    return c;
  }
  bool lidded(float x, float z) const {  // under one of them, or on top of it
    float a, o;
    const Underpass *c = cutAt(x, z);
    return c && !c->rail && c->find(x, z, a, o) && fabsf(o) < c->W && c->lidded(a);
  }
  float lift(float x, float z, vec2 *slope = nullptr) const {  // the ground: the land, the bottom of a cut or the bank of a creek
    vec2 g{0, 0};
    const float y = plain(x, z, slope), d = dip(x, z, &g);
    if (slope) *slope = *slope - g;
    return y - d;
  }
  float plain(float x, float z, vec2 *slope = nullptr) const {  // as if no bank sloped: what decks and raised roads go by
    const float y = land(x, z, slope);
    if (!cutAt(x, z)) return y;
    vec2 g{0, 0};
    const float d = sunk(x, z, &g);
    if (slope) *slope = *slope - g;
    return y - d;
  }
  // How far a raised road or its sidewalk lies above the ground here, 0: none does.
  float roadOver(vec2 p) const {
    if (roadsIn.empty() || p.x < x0 || p.y < z0 || p.x >= x1 || p.y >= z1) return 0;
    for (int id : roadsIn[(size_t)iz(p.y) * nx + ix(p.x)]) {
      const TownRoad &r = road[id];
      if (r.tunnel() || !r.high()) continue;
      for (size_t i = 0; i + 1 < r.p.size(); i++) {
        const vec3 a = r.p[i], b = r.p[i + 1];
        const vec2 q{a.x, a.z}, d{b.x - a.x, b.z - a.z};
        const float t = clampf(dot(p - q, d) / std::max(.01f, dot(d, d)), 0, 1), y = lerp(a.y, b.y, t);
        if (y > .15f && len(p - q - d * t) < r.hw + (r.town() ? 2.6f : 1.6f)) return up({p.x, y, p.y}, r.atop).y - lift(p.x, p.y);
      }
    }
    return 0;
  }
  vec3 onLand(vec3 p) const { return {p.x, p.y + land(p.x, p.z), p.z}; }
  float lift(vec3 p) const { return lift(p.x, p.z); }
  float waterAt(float x, float z) const { return grid(hill, x, z) - grid(deep, x, z); }
  // Of the crossings at its ends none is there: a short piece inside of one wide crossing, or a right turn behind an island. L: metres of road. Paint and people go by this.
  bool uncrossed(const TownRoad &r, float L) const {
    const Node &a = node[r.n0], &b = node[r.n1];
    return (a.signal && b.signal && L < 45 && len(a.group - b.group) < 26) || (!r.back && r.fwd == 1 && r.rank == 3 && !*text(r.name));
  }
  vec3 up(vec3 p, bool atop = false) const { return atop ? onLand(p) : vec3{p.x, p.y + (p.y > .3f ? plain(p.x, p.z) : lift(p)), p.z}; }  // a raised road does not follow a bank below it. atop: of a road that goes over a cut, its heights are above the land
  // Normal as light should see it: no creases.
  vec3 shine(float x, float z) const {
    const float e = terrace.in(x, z) ? 1 : oval.in(x, z) ? 3 : 11;
    return norm(vec3{land(x - e, z) - land(x + e, z), 2 * e, land(x, z - e) - land(x, z + e)});
  }
  static vec3 normal(vec2 slope) { return norm(vec3{-slope.x, 1, -slope.y}); }
  // A line over the ground, with a point wherever it would else leave it by more than a few centimetres.
  std::vector<vec3> draped(const std::vector<vec3> &p, bool atop = false) const {  // atop: over the lid of a cut, not through it
    const auto up = [&](vec3 q) { return this->up(q, atop); };
    std::vector<vec3> o;
    for (size_t i = 0; i < p.size(); i++) {
      const vec3 b = up(p[i]);
      if (i) {
        const vec3 a = o.back(), d = p[i] - p[i - 1];
        const int n = std::max(1, (int)ceilf(len(flat(d)) / 5));
        vec3 from = a;
        for (int k = 1; k < n; k++) {
          const vec3 q = up(p[i - 1] + d * ((float)k / n)), e = up(p[i - 1] + d * ((k + 1.f) / n));
          const float t = len(flat(q - from)) / std::max(.01f, len(flat(e - from)));
          if (fabsf(lerp(from.y, e.y, t) - q.y) > .015f) o.push_back(from = q);
        }
      }
      o.push_back(b);
    }
    return o;
  }
  int ix(float x) const { return std::max(0, std::min(nx - 1, (int)floorf((x - x0) / T))); }
  int iz(float z) const { return std::max(0, std::min(nz - 1, (int)floorf((z - z0) / T))); }
  const char *text(int i) const { return str[i].c_str(); }
  // Shops of a wall get a bay each, as near where they are mapped as the others let them, those with a known front before the rest. Done once: walls, doors and the map go by the same x.
  void settle(TownHouse &h) const {
    if (h.kind == TB_STORE || h.kind == TB_ROW)
      for (auto &p : plazas) if (p.place(h)) return;
    const TownLook &look = looks[h.look];
    if (h.kind == TB_STATION || (h.kind == TB_CIVIC && !look.has("seatwall"))) return;
    const int c = (int)h.p.size();
    const bool own = look.has("own");  // cut to the width of its front
    // Civic buildings have no shop bays, but can have a hand-placed door.
    const int walls = h.kind == TB_CIVIC ? 0 : c;
    for (int e = 0; e < walls; e++) {
      std::vector<int> s;
      for (size_t i = 0; i < h.shop.size(); i++)
        if (h.shop[i].wall == e) s.push_back((int)i);
      const vec2 d = h.p[(e + 1) % c] - h.p[e];
      const float w = sqrtf(d.x * d.x + d.y * d.y);
      if (s.empty() || (s.size() == 1 && w > 17 && h.kind != TB_ROW && h.kind != TB_OFFICE && h.kind != TB_FLATS && h.kind != TB_GLASS)) continue;  // one shop with the whole of a low wall
      const int most = std::max(1, (int)(w / 3.2f));  // as SLOT in tools/city_fronts.py
      while ((int)s.size() > most) {  // no room: out goes one from the middle that nobody knows by sight
        size_t o = s.size() / 2;
        for (size_t q = 0; q < s.size(); q++)
          if (const size_t m = (s.size() / 2 + q) % s.size(); !front(h.shop[s[m]].name)) {
            o = m;
            break;
          }
        h.shop[s[o]].wall = 255;
        s.erase(s.begin() + o);
      }
      const int n = (int)s.size();
      if (own && n > 1) {  // others under the same front: they have a narrow bay each, it has the rest
        int f = -1;
        for (int i = 0; i < n; i++)
          if (front(h.shop[s[i]].name)) f = i;
        if (f >= 0) {
          const float g = std::min(3.4f / w, .45f / (n - 1));
          float at = 0;
          for (int i = 0; i < n; i++) {
            TownHouse::Shop &o = h.shop[s[i]];
            o.bays = n, o.bay = i, o.share = i == f ? 1 - g * (n - 1) : g;
            o.x = at + o.share * .5f;
            at += o.share;
          }
          continue;
        }
      }
      const float bay = h.kind == TB_ROW ? std::max(3.2f, looks[h.look].num("baysize", 7.2f)) : 8.5f;
      const int k = own && n == 1 && front(h.shop[s[0]].name) ? 1 : std::max(n, std::min(most, (int)roundf(w / bay)));
      struct Run {
        float at, w;  // bays from the left less the shops before it: the same for a run of neighbours, weighed
        int n;
      };
      std::vector<Run> run;
      for (int i = 0; i < n; i++) {
        run.push_back({h.shop[s[i]].x * k - .5f - i, front(h.shop[s[i]].name) ? 12.f : 1.f, 1});
        while (run.size() > 1 && run[run.size() - 2].at >= run.back().at) {
          const Run b = run.back();
          run.pop_back();
          Run &q = run.back();
          q = {(q.at * q.w + b.at * b.w) / (q.w + b.w), q.w + b.w, q.n + b.n};
        }
      }
      int i = 0;
      for (auto &q : run)
        for (int j = 0; j < q.n; j++, i++) {
          TownHouse::Shop &o = h.shop[s[i]];
          o.bays = k;
          o.bay = (int)std::max(0.f, std::min((float)(k - n), roundf(q.at))) + i;
          o.x = (o.bay + .5f) / k;
        }
    }
    // A hand-drawn entrance is measured from the left as seen from the street.
    // Keep one door for a shop mapped on two walls, retaining its index for hours.
    auto seat = [&](const char *wall, const char *offset, const char *name) {
      if (h.shop.empty() || !look.has(wall) || !look.has(offset)) return;
      const int e = (int)look.num(wall, -1);
      const float x = look.num(offset, -1);
      if (e >= 0 && e < c) {
        const float w = len(h.p[e] - h.p[(e + 1) % c]);
        if (w > 0 && x >= 0 && x <= w) {
          bool placed = false;
          for (auto &s : h.shop) {
            if (look.has(name) ? !look.is(name, text(s.name)) : s.name != h.shop.front().name) continue;
            if (placed) s.wall = 255;
            else {
              s.wall = e, s.x = x / w, s.bay = s.bays = 0, s.share = 0;
              placed = true;
            }
          }
        }
      }
    };
    seat("seatwall", "seatx", "seatname");
    if (look.has("seatname2")) seat("seatwall2", "seatx2", "seatname2");
    if (look.has("seatname3")) seat("seatwall3", "seatx3", "seatname3");
    h.shop.erase(std::remove_if(h.shop.begin(), h.shop.end(), [&](const TownHouse::Shop &q) { return q.wall == 255; }), h.shop.end());
  }
  const TownLook *front(int nm) const {
    const auto i = fronts.find(nm);
    return i == fronts.end() ? nullptr : &i->second;
  }
  bool central(vec2 p) const {  // down town
    for (int i : roadsIn[(size_t)iz(p.y) * nx + ix(p.x)])
      if (road[i].core()) return true;
    return false;
  }
  const TownLook *style(const char *name) const {
    for (auto &q : styles)
      if (q.is("name", name)) return &q;
    return nullptr;
  }
  // One of them for a shop nobody has described: made for such a building (row plaza box big office), as often as it is seen in such a part of town. None while "looks_everywhere" is off.
  const TownLook *style(const char *kind, vec2 p, uint32_t seed) const {
    if (styles.empty() || say("looks_everywhere", "0") != "1") return nullptr;
    std::string place = "main_road";
    float best = 900, all_ = 0;
    for (auto &q : district) {
      const vec2 d = q.p - p;
      const float l = sqrtf(d.x * d.x + d.y * d.y);
      if (l < best) best = l, place = say(("street_" + std::string(text(q.name))).c_str(), "main_road");
    }
    if (place == "main_road" && central(p)) place = "downtown";
    const auto weight = [&](const TownLook &q) { return q.is("kind", kind) ? q.num(place.c_str(), strcmp(kind, "row") ? 1.f : 0.f) : 0.f; };
    for (int again = 0; again < 2 && all_ <= 0; again++) {  // a row on a main road is one of a village
      for (auto &q : styles) all_ += weight(q);
      if (all_ <= 0) place = "village";
    }
    float at = (seed * 2654435761u >> 12) / 1048576.f * all_;
    for (auto &q : styles)
      if (const float w = weight(q); w > 0 && (at -= w) <= 0) return &q;
    return nullptr;
  }
  // Local colour from the pack's "look": what is printed on police cars, shirts and so on; or, where it says nothing, the usual.
  std::string say(const char *key, const char *usual) const {
    const std::string k = std::string("\n") + key + "=";
    const size_t a = look.find(k);
    if (!on || a == std::string::npos) return usual;
    const size_t b = a + k.size();
    return look.substr(b, look.find('\n', b) - b);
  }
  // Colours of a kind of wall here ("palette" in the city's file), else the usual ones. One is taken by n.
  unsigned shade(const char *key, int n, std::initializer_list<unsigned> usual) const {
    const std::string s = say(key, "");
    const int k = (int)(s.size() + 1) / 7;
    return k ? (unsigned)strtoul(s.c_str() + n % k * 7, nullptr, 16) : *(usual.begin() + n % (int)usual.size());
  }
  unsigned ink(const char *key, unsigned usual) const {
    const std::string s = say(key, "");
    return s.empty() ? usual : (unsigned)strtoul(s.c_str(), nullptr, 16);
  }
  TownClass rough(float x, float z) const {  // from the overview: for places far away
    const int a = (int)floorf((x - x0) / 8), b = (int)floorf((z - z0) / 8);
    return a < 0 || b < 0 || a >= nx * 32 || b >= nz * 32 ? TC_GRASS : (TownClass)over[(size_t)b * nx * 32 + a];
  }
  // At the start the whole city is asked about its ground: 600 MB if every tile stayed. While one of these lives, this thread keeps only the last tiles nobody had. A tile is good until the next is asked for.
  struct Glance {
    std::map<size_t, std::unique_ptr<TownTile>> own;
    Glance *was = now();
    Glance() { now() = this; }
    ~Glance() { now() = was; }
    Glance(const Glance &) = delete;
    Glance &operator=(const Glance &) = delete;
    static Glance *&now() {
      static thread_local Glance *g = nullptr;
      return g;
    }
  };
  // A tile is unpacked when first asked for and stays: all of London is 1.4 GB. Any thread.
  const TownTile &get(int a, int b) const {
    const size_t id = (size_t)b * nx + a;
    std::atomic<TownTile *> &s = tile[id];
    if (TownTile *t = s.load(std::memory_order_acquire)) return *t;
    if (Glance *g = Glance::now()) {
      if (auto q = g->own.find(id); q != g->own.end()) return *q->second;
      if (g->own.size() >= 256) g->own.clear();
      return *(g->own[id] = std::unique_ptr<TownTile>(parse(a, b)));
    }
    std::lock_guard<std::mutex> l(lock[(a + b * 5) & 15]);
    if (TownTile *t = s.load(std::memory_order_acquire)) return *t;
    TownTile *t = parse(a, b);
    s.store(t, std::memory_order_release);
    return *t;
  }
  TownTile *parse(int a, int b) const {
    TownTile *t = new TownTile;
    t->x0 = x0 + a * T;
    t->z0 = z0 + b * T;
    uint32_t d[3];
    memcpy(d, &all[dir + ((size_t)b * nx + a) * 12], 12);
    if (!d[1] || (size_t)d[0] + d[1] > all.size()) return t;
    const std::vector<uint8_t> u = inflate_(&all[d[0]], d[1], d[2]);
    if (u.empty()) return t;
    In in{u.data(), u.data() + u.size()};
    auto xy = [&] {
      const float x = in.g<int16_t>() / 64.f, z = in.g<int16_t>() / 64.f;
      return vec2{t->x0 + x, t->z0 + z};
    };
    t->layer.resize(in.g<uint8_t>());
    for (size_t k = 0; k < t->layer.size(); k++) {
      TownLayer &l = t->layer[k];
      l.k = (TownClass)in.g<uint8_t>();
      l.v.resize(in.g<uint32_t>());
      l.i.resize(in.g<uint32_t>());
      const bool dips = (int)l.k & 128;
      l.k = (TownClass)((int)l.k & 127);
      in.steps(l.v.size(), 2, [&](size_t n, uint32_t q) { l.v[n].x = t->x0 + (int16_t)q / 64.f; });
      in.steps(l.v.size(), 2, [&](size_t n, uint32_t q) { l.v[n].y = t->z0 + (int16_t)q / 64.f; });
      if (dips && (l.k == TC_LOT || l.k == TC_APRON)) {
        // Signed cm below the road. Keep the rise separate from the hill beneath it.
        l.up.resize(l.v.size());
        in.steps(l.v.size(), 2, [&](size_t n, uint32_t q) { l.up[n] = (uint8_t)clampf(-(int16_t)q * 2.55f / CURB + .5f, 0, 255); });
      } else if (dips) l.dip.resize(l.v.size()), in.steps(l.v.size(), 2, [&](size_t n, uint32_t q) { l.dip[n] = (int16_t)q; });
      if (l.k == TC_BANK) {
        l.up.resize(l.v.size());
        for (auto &q : l.up) q = in.g<uint8_t>();
      }
      const int wide = l.v.size() < 65536 ? 2 : 4;
      uint32_t fresh = 0;  // corners used so far: each is told by how long ago it was new, 0 is the next one. See lace() in tools/city_bake.py
      in.steps(l.i.size(), wide, [&](size_t n, uint32_t q) { l.i[n] = q ? fresh - std::min(q, fresh) : fresh++; }, false);
      if (fresh > l.v.size()) l.i.clear();
    }
    sides.cut(*t);
    for (const auto &s : flights) s.cut(*t, [&](vec2 p) { return grid(deep, p.x, p.y); });
    if (!plazas.empty()) Plaza::pave(*t);
    for (size_t k = 0; k < t->layer.size(); k++) {
      TownLayer &l = t->layer[k];
      for (uint32_t i = 0; i + 2 < l.i.size() && l.k != TC_SOFFIT; i += 3) {
        vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
        for (int c = 0; c < 3; c++) {
          const vec2 q = l.v[l.i[i + c]];
          lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
          hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
        }
        auto c = [](float v) { return std::max(0, std::min(31, (int)floorf(v / 8))); };
        for (int z = c(lo.y - t->z0); z <= c(hi.y - t->z0); z++)
          for (int x = c(lo.x - t->x0); x <= c(hi.x - t->x0); x++) t->bin[z * 32 + x].push_back((uint32_t)k << 24 | i / 3);
      }
    }
    for (auto &e : t->edge) {
      e.resize(in.g<uint32_t>());
      for (auto &q : e) {
        const vec2 m = xy(), n = xy();
        q = {m.x, m.y, n.x, n.y};
      }
    }
    t->brim.resize(in.g<uint32_t>());
    for (auto &q : t->brim) q.x = in.g<int16_t>() * .01f, q.y = in.g<int16_t>() * .01f;
    t->house.resize(in.g<uint16_t>());
    for (auto &h : t->house) {
      h.kind = in.g<uint8_t>();
      h.era = h.kind >> 6;
      h.kind &= 63;
      h.floors = in.g<uint8_t>();
      h.H = in.g<uint16_t>() * .01f;
      h.y0 = in.g<uint16_t>() * .01f;
      h.base = in.g<int16_t>() * .01f;
      h.look = in.g<uint16_t>();
      if (h.look >= (int)looks.size()) h.look = 0;
      h.seed = in.g<uint16_t>();
      h.front = in.g<uint32_t>();
      h.main = in.g<uint8_t>();
      h.name = in.g<uint16_t>();
      h.p.resize(in.g<uint8_t>());
      for (auto &q : h.p) q = xy();
      h.part.resize(in.g<uint8_t>());
      for (auto &q : h.part) {
        q.resize(in.g<uint8_t>());
        for (auto &i : q) i = in.g<uint8_t>();
      }
    }
    for (int n = in.g<uint16_t>(), i = 0; i < n; i++) {
      const int h = in.g<uint16_t>(), w = in.g<uint8_t>(), x = in.g<uint8_t>(), k = in.g<uint8_t>(), s = in.g<uint16_t>(), sells = in.g<uint8_t>();
      if (h < (int)t->house.size() && s > 0 && s < (int)str.size()) t->house[h].shop.push_back({s, w, x / 255.f, (char)k, (char)sells, -1, i});
    }
    for (auto &h : t->house) settle(h), slab(h);
    t->fence.resize(in.g<uint16_t>());
    for (auto &q : t->fence) q.a = xy(), q.b = xy(), q.kind = in.g<uint8_t>();
    t->tree.resize(in.g<uint16_t>());
    for (auto &q : t->tree) {
      q.p = xy();
      q.kind = in.g<uint8_t>();
      q.size = in.g<uint8_t>();
    }
    if (!plazas.empty()) Plaza::fell(*t);
    const uint8_t surveys = in.g<uint8_t>();
    t->known = surveys & 1;
    t->hydro = surveys & 2;
    t->wired = surveys & 4;
    const int nf = in.g<uint16_t>();
    t->fixed.reserve(nf);
    vec2 drop;
    TownTile::Pylon start{};
    int lo = -1;
    for (int i = 0; i < nf; i++) {
      TownTile::Fixed q;
      q.kind = in.g<uint8_t>(), q.p = xy();
      const uint8_t tag = in.g<uint8_t>();
      q.yaw = tag * (TAU / 256);
      if (q.kind >= TownTile::FX_TOWER && q.kind <= TownTile::FX_STATION) {
        const TownTile::Pylon tower{q.p, tag};
        if (q.kind == TownTile::FX_TOWER) t->pylon.push_back(tower);
        if (q.kind == TownTile::FX_STATION) t->station.push_back(tower);
        if (q.kind == TownTile::FX_FROM) start = tower;
        if (q.kind == TownTile::FX_TO) t->transmission.emplace_back(start, tower);
        continue;
      }
      if (q.kind == TownTile::FX_DROP) {
        drop = q.p, lo = tag;
        continue;
      }
      if (q.kind == TownTile::FX_EAVE && lo >= 0) {
        const float y = (int16_t)(lo | (tag << 8)) * .01f;
        t->service.push_back({drop, {q.p.x, y + CURB, q.p.y}});
        lo = -1;
        continue;
      }
      if (t->wired && (q.kind == TownTile::FX_POLE || q.kind == TownTile::FX_POLELAMP)) q.arms = 0;
      if (q.kind == TownTile::FX_ARMS)
        for (auto &p : t->fixed)
          if (p.arms == 0 && p.p.x == q.p.x && p.p.y == q.p.y) p.arms = tag;
      if (q.kind != TownTile::FX_ARMS) t->fixed.push_back(q);
    }
    t->wire.resize(in.g<uint16_t>());
    for (auto &q : t->wire) {
      const vec2 a = xy(), b = xy();
      q = {a.x, a.y, b.x, b.y};
    }
    t->wall.resize(in.g<uint16_t>());
    for (auto &q : t->wall) {
      q.kind = in.g<uint8_t>();
      q.p.resize(in.g<uint8_t>());
      for (auto &v : q.p) v = xy();
    }
    if (in.p + 4 <= in.e && !memcmp(in.p, "HOU1", 4)) {  // what tools/city_houses.py knows; older packs end here
      in.p += 4;
      for (auto &h : t->house) {
        TownHouse::Plan q;
        if (!(q.style = in.g<uint8_t>())) continue;
        q.year = 1800 + in.g<uint8_t>();
        q.gate = in.g<uint8_t>(), q.gx = in.g<uint8_t>() * .1f, q.gw = in.g<uint8_t>() * .1f, q.door = in.g<uint8_t>(), q.dx = in.g<uint8_t>() * .1f;
        q.driveX = in.g<int16_t>() * .1f, q.driveZ = in.g<int16_t>() * .1f, q.driveHalf = in.g<uint8_t>() * .1f;
        q.box.resize(in.g<uint8_t>());
        float top = 0;
        for (auto &b : q.box) {
          for (float *v : {&b.x0, &b.x1, &b.z0, &b.z1}) *v = in.g<int16_t>() * .1f;
          b.eave = in.g<uint8_t>() * .1f, b.rise = in.g<uint8_t>() * .1f, b.form = in.g<uint8_t>();
          top = std::max(top, b.eave);
        }
        if (in.p > in.e || q.style > (int)homely.size() || q.box.empty() || h.main >= (int)h.p.size() || q.door >= (int)h.p.size() || (q.gate != 255 && q.gate >= (int)h.p.size())) continue;
        h.H = top + .4f, h.floors = top < 4.2f ? 1 : top < 7.3f ? 2 : 3;
        h.plan = std::move(q);
      }
    }
    if (in.p + 6 <= in.e && !memcmp(in.p, "OPN1", 4)) {  // opening hours, tools/city_hours.py
      in.p += 4;
      std::map<int, int> of;
      for (int n = in.g<uint16_t>(); n > 0; n--) {
        const int i = in.g<uint16_t>();
        of[i] = in.g<uint16_t>();
      }
      for (auto &h : t->house)
        for (auto &s : h.shop)
          if (const auto q = of.find(s.nth); q != of.end() && q->second < (int)weeks.size()) s.week = q->second;
    }
    if (file == "london-on") {
      static const vec2 lights[] = {
#include "dealer_lamps.inc"
      };
      for (vec2 p : lights)
        if (p.x >= t->x0 && p.x < t->x0 + T && p.y >= t->z0 && p.y < t->z0 + T &&
            std::none_of(t->fixed.begin(), t->fixed.end(), [&](const auto &q) { return len(q.p - p) < 2.5f; }))
          t->fixed.push_back({p, 0, TownTile::FX_LOTLIGHT});
    }
    sides.clear(*t);
    clearCrossings(*t);
    return t;
  }
  // The surveyed poles can predate a corner rebuild. Once the actual kerbs
  // are known, move obstructions to the nearest clear patch beside the ramp.
  // During parse only this tile is available, even if a wire crosses its edge.
  void clearCrossings(TownTile &t) const {
    std::vector<size_t> gone;
    for (auto &f : t.fixed) {
      const bool sign = f.kind >= TownTile::FX_SIGN && f.kind <= TownTile::FX_SIGN_END;
      if (f.kind > TownTile::FX_YIELD && f.kind != TownTile::FX_LAMP2 && f.kind != TownTile::FX_TRASH && !sign) continue;
      if (f.p.x >= t.x0 + T || f.p.y >= t.z0 + T) continue;
      // A widened corner can put a pole or a sign in the road. Lamps do stand on the deck of a bridge.
      const TownClass ground = t.at(f.p.x, f.p.y);
      const bool inRoad = ground == TC_ROAD || ground == TC_SETT || (ground == TC_DECK && f.kind == TownTile::FX_STOP);
      if (!inRoad && !onCrossing(f.p, 2, true)) continue;
      const auto fits = [&](vec2 p) {
        if (p.x < t.x0 + .3f || p.y < t.z0 + .3f || p.x > t.x0 + T - .3f || p.y > t.z0 + T - .3f) return false;
        for (vec2 d : {vec2{0, 0}, vec2{.25f, 0}, vec2{-.25f, 0}, vec2{0, .25f}, vec2{0, -.25f}}) {
          const TownClass k = t.at(p.x + d.x, p.y + d.y);
          if (low(k) || k == TC_WATER || k == TC_HARD) return false;
        }
        if (onCrossing(p, 2, false)) return false;
        if (sign) {  // Keep the sign on its corner.
          const vec2 d = p - f.p;
          bool off = !inRoad;
          for (float s = .5f; s < len(d); s += .5f) {
            const vec2 q = f.p + norm(d) * s;
            const TownClass k = t.at(q.x, q.y);
            const bool road = k == TC_ROAD || k == TC_SETT || k == TC_DECK;
            if (road && off) return false;
            off |= !road;
          }
        }
        for (auto &q : t.fixed)
          if (&q != &f && len(p - q.p) < 1) return false;
        return t.clearOfHouses(p, .6f);
      };
      bool found = false;
      for (float r = .5f; r <= (inRoad ? 16 : 7) && !found; r += .5f)
        for (int i = 0; i < 16; i++) {
          const float a = i * TAU / 16 + (inRoad ? f.yaw - PI * .5f : 0);
          const vec2 p = f.p + vec2{cosf(a), sinf(a)} * r;
          if (!fits(p)) continue;
          if (f.kind == TownTile::FX_POLE || f.kind == TownTile::FX_POLELAMP || f.kind == TownTile::FX_LAMP) t.movedPole.push_back({f.p.x, f.p.y, p.x, p.y});
          f.p = p;
          found = true;
          break;
        }
      const auto wired = [&](const auto &w) { return (w.x == f.p.x && w.y == f.p.y) || (w.z == f.p.x && w.w == f.p.y); };
      if (!found && inRoad && f.kind != TownTile::FX_POLE && f.kind != TownTile::FX_POLELAMP && std::none_of(t.wire.begin(), t.wire.end(), wired)) gone.push_back(&f - t.fixed.data());
    }
    for (; !gone.empty(); gone.pop_back()) t.fixed.erase(t.fixed.begin() + gone.back());
  }
  vec2 wireEnd(vec2 p) const {
    for (auto &q : get(ix(p.x), iz(p.y)).movedPole)
      if (p.x == q.x && p.y == q.y) return {q.z, q.w};
    return p;
  }
  TownClass at(float x, float z) const {
    if (!(x >= x0 && z >= z0 && x < x1 && z < z1)) {
      bool road;
      verge(x, z, &road);
      return road ? TC_ROAD : TC_GRASS;
    }
    return get(ix(x), iz(z)).at(x, z);
  }
  // Of the dry land, or the bed where there is water. y: whoever asks from below a deck is told of the bed under it.
  float height(float x, float z, float y = 1e9f, TownClass *what = nullptr, vec3 *n = nullptr) const {
    vec2 s;
    float H = plain(x, z, &s);
    if (float a; y < H - .9f && !dug.empty())  // on the tracks below a street
      if (const Underpass *c = bore(x, z, &a); c && c->lidded(a)) {
        if (what) *what = TC_GRAVEL;
        if (n) *n = {0, 1, 0};
        return c->deep(a);
      }
    float up = -1;
    TownClass k = TC_GRASS;
    bool wet = false;
    vec3 bank{0, 1, 0};
    TownTile::Shore sh;
    if (past(x, z)) {
      bool road;
      up = verge(x, z, &road);
      if (what) *what = road ? TC_ROAD : TC_GRASS;
      if (n) *n = normal(s);
      return H + up;
    }
    if (x >= x0 && z >= z0 && x < x1 && z < z1) k = get(ix(x), iz(z)).at(x, z, &up, &bank, &wet, &sh);
    if (wet && y < H - .9f) k = TC_WATER;
    if (k == TC_WATER) {
      if (what) *what = k;
      if (n) *n = normal({-sh.fall.x, -sh.fall.y});
      return waterAt(x, z) - sh.bed;
    }
    H -= sh.dip, s = s - sh.slope;
    if (what) *what = k;
    if (n) *n = bank.y > .9999f ? normal(s) : normal({s.x - bank.x / bank.y, s.y - bank.z / bank.y});
    return H + (up >= 0 ? up : low(k) ? 0 : CURB);
  }
  float lotRise(vec2 p) const {  // driveway finishes and parking lines are laid before drape()
    if (past(p.x, p.y)) return 0;
    float y = 0;
    return get(ix(p.x), iz(p.y)).at(p.x, p.y, &y) == TC_LOT ? y : 0;
  }
  bool wet(float x, float z) const {  // water, also under a bridge
    bool w = false;
    if (x >= x0 && z >= z0 && x < x1 && z < z1) get(ix(x), iz(z)).at(x, z, nullptr, nullptr, &w);
    return w;
  }
  static bool low(TownClass k) { return k == TC_ROAD || k == TC_LOT || k == TC_DECK || k == TC_APRON || k == TC_GRAVEL || k == TC_SETT || k == TC_SOFFIT; }  // base level before the heights of individual corners
  // Is the police station at or near a place the second force's? Told by its name.
  bool secondForce(vec2 q, float r, bool usual) const {
    float bd = r;
    for (auto &p : poi)
      if (const float d = len(p.p - q); p.kind == 3 && d < bd) {
        bd = d;
        usual = false;
        const std::string want = say("highway_home", "PROVINCIAL") + "|";
        for (size_t a = 0, b; (b = want.find('|', a)) != std::string::npos; a = b + 1) usual |= b > a && str[p.name].find(want.substr(a, b - a)) != std::string::npos;
      }
    return usual;
  }
  int districtOf(float x, float z) const {
    int b = 0;
    float bd = 1e30f;
    for (size_t i = 0; i < district.size(); i++) {
      const float d = (district[i].p.x - x) * (district[i].p.x - x) + (district[i].p.y - z) * (district[i].p.y - z);
      if (d < bd) {
        bd = d;
        b = (int)i;
      }
    }
    return b;
  }
};
static Town gTown;
static std::string farText(float m) { return gTown.on ? fmt("%.0f m", m) : fmt("%.0f ft", m * 3.28f); }
// Where a new game starts, and where the player goes when there is nowhere else.
static vec3 startAt() { return gTown.on ? gTown.up({gTown.spawn.x, .2f, gTown.spawn.z}) : vec3{-33, 0, -1}; }
// Which city: the one named on the command line or in GRIDLOCK_CITY, else the last one played, else London, else any there is.
// "new-york" is the built-in one the program began with, kept for later work: only by name, or when there is no pack at all.
static char **gArgv = nullptr;
static std::string cityNote() {
  const char *h = getenv("HOME");
#ifdef _WIN32
  return h ? std::string(h) + "/AppData/Local/Forest City/city.txt" : "";
#elif defined(__linux__)
  return h ? std::string(h) + "/.local/share/gridlock-02/city.txt" : "";
#else
  return h ? std::string(h) + "/Library/Application Support/GRIDLOCK 02/city.txt" : "";
#endif
}
static void chooseCity(int argc, char **argv) {
  gArgv = argv;
  std::string c;
  if (FILE *f = fopen(cityNote().c_str(), "r")) {
    char b[200] = "";
    if (fgets(b, sizeof b, f)) c = std::string(b).substr(0, strcspn(b, "\n"));
    fclose(f);
  }
  if (c.empty() || c == "new-york") c = "london-on";
  if (const char *e = getenv("GRIDLOCK_CITY")) c = e;
  if (argc > 1) c = argv[1];
  if (c == "new-york" || gTown.load(c)) return;
  fprintf(stderr, "no city \"%s\" in %s\n", c.c_str(), Town::folder().c_str());
  for (auto &f : Town::list())
    if (gTown.load(f)) return;
}
static void goToCity(const std::string &file) {  // after everything is saved and closed. Does not come back
  const std::string n = cityNote(), d = n.substr(0, n.rfind('/')), c = file.empty() ? "new-york" : file;
  for (size_t i = 1; i <= d.size(); i++)
    if (i == d.size() || d[i] == '/') mkdir(d.substr(0, i).c_str(), 0755);
  if (FILE *f = fopen(n.c_str(), "w")) {
    fprintf(f, "%s\n", c.c_str());
    fclose(f);
  }
  unsetenv("GRIDLOCK_CITY");
#ifdef _WIN32
  winRestart(c.c_str());
  exit(1);
#else
#ifdef __linux__
  const char *self = "/proc/self/exe";
#else
  const char *self = gArgv[0];
#endif
  execl(self, gArgv[0], c.c_str(), (char *)nullptr);
#endif
}
