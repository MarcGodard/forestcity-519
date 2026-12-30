// ============================================================================
//  5. THE WORLD
//     The city is cut into tiles. Worker threads build a tile's mesh, solids,
//     grindable edges and props with a Kit; the World keeps the tiles around
//     the player loaded and answers every question about the ground and walls.
// ============================================================================

enum Surf { SF_ASPHALT, SF_CONCRETE, SF_WOOD, SF_METAL, SF_BRICK, SF_GRASS, SF_DIRT, SF_WATER, SF_ICE, SF_SNOW, SF_PACKED };  // the last two only for marks and what is thrown up: loose and driven snow, see snow.h
enum SolidType { SOL_BOX, SOL_WEDGE, SOL_QUARTER, SOL_CYL, SOL_POLY };
struct Solid {
  SolidType t;
  float cx, cz, hx, hz, cs, sn, y0, ya, yb, R;
  int surf;
  bool thin;
  uint8_t rim = 0;    // piece of the wall round the speedway (1) or before its pits (2): a car slides along the whole of it, see Contacts::rims()
  bool heap = false;  // rubble: no body of its own, the land is so much higher there, see World::over()
  int prop = -1, np = 0, house = -1;  // house: see wreck.h
  int ring = 0;                       // pieces of one bowl: its platforms are no walls to whoever rides up beside them
  vec2 pt[6];  // wedge/quarter rise along local +x from ya to yb. poly: convex outline pt[0..np) around (cx, cz), wound so the inside is on the left of each
               // edge in (x, z). prop: index into World::prop, or -1
  void sink() { heap = true, y0 = ya = yb = -1e6f; }
  float edge(float u, float v,
             vec2 *n = nullptr) const {  // poly only: signed distance to the outline, negative inside, and the outward normal of the nearest side
    float d = -1e9f;
    for (int i = 0; i < np; i++) {
      vec2 a = pt[i], e = norm(pt[(i + 1) % np] - a), o{e.y, -e.x};
      float q = (u - a.x) * o.x + (v - a.y) * o.y;
      if (q > d) {
        d = q;
        if (n) *n = o;
      }
    }
    return d;
  }
  bool local(float x, float z, float &u, float &v, float pad = 0) const {
    float dx = x - cx, dz = z - cz;
    if (t == SOL_POLY) {
      u = dx;
      v = dz;
      return fabsf(dx) <= hx + pad && fabsf(dz) <= hz + pad && edge(u, v) <= pad;
    }
    u = dx * cs + dz * sn;
    v = -dx * sn + dz * cs;
    if (t == SOL_CYL) return u * u + v * v <= (hx + pad) * (hx + pad);
    return fabsf(u) <= hx + pad && fabsf(v) <= hz + pad;
  }
  float top(float u, float *slope = nullptr) const {
    if (t == SOL_BOX || t == SOL_CYL || t == SOL_POLY) {
      if (slope) *slope = 0;
      return yb;
    }
    float s = clampf(u + hx, 0, 2 * hx), H = yb - ya;
    if (t == SOL_WEDGE) {
      if (slope) *slope = H / (2 * hx);
      return ya + H * s / (2 * hx);
    }
    float q = sqrtf(std::max(R * R - s * s, 1e-4f));
    if (slope) *slope = s / q;
    return ya + R - q;
  }
  vec2 reach() const {
    return t == SOL_CYL ? vec2{hx, hx} : t == SOL_POLY ? vec2{hx, hz} : vec2{fabsf(cs) * hx + fabsf(sn) * hz, fabsf(sn) * hx + fabsf(cs) * hz};
  }  // half extents on the map
  // Pushes a circle at (x, z) out of the footprint. Returns false when it does not touch.
  bool push(float x, float z, float r, vec2 &w) const {
    float u, v;
    if (!local(x, z, u, v, r)) return false;
    vec2 p{0, 0};
    if (t == SOL_POLY) {
      vec2 n;
      float d = edge(u, v, &n);
      w = n * (r - d);
      return true;
    }
    if (t == SOL_CYL) {
      float l = sqrtf(u * u + v * v);
      if (l < 1e-4f)
        p = {r + hx, 0};
      else {
        float k = (hx + r - l) / l;
        p = {u * k, v * k};
      }
    } else {
      float cu = clampf(u, -hx, hx), cv = clampf(v, -hz, hz), du = u - cu, dv = v - cv, l = sqrtf(du * du + dv * dv);
      if (l > 1e-5f) {
        if (l >= r) return false;
        float k = (r - l) / l;
        p = {du * k, dv * k};
      } else {
        float px = hx - fabsf(u), pz = hz - fabsf(v);
        if (t != SOL_BOX) px = u > 0 ? px : 1e9f;
        if (px < pz)
          p = {sgn(u) * (px + r), 0};
        else
          p = {0, sgn(v) * (pz + r)};
      }  // centre is inside: leave through the nearest face
    }
    w = {p.x * cs - p.y * sn, p.x * sn + p.y * cs};
    return true;
  }
  // Entry distance of a ray, or best when it misses.
  float hit(vec3 o, vec3 d, float best) const {
    float ox = o.x - cx, oz = o.z - cz, t0 = 0, t1 = best;
    auto slab = [&](float p, float q, float a, float b) {
      if (fabsf(q) < 1e-6f) {
        if (p < a || p > b) t1 = -1;
        return;
      }
      float x = (a - p) / q, y = (b - p) / q;
      if (x > y) std::swap(x, y);
      t0 = std::max(t0, x);
      t1 = std::min(t1, y);
    };
    slab(o.y, d.y, y0, std::max(ya, yb));
    if (t == SOL_POLY) {
      for (int i = 0; i < np && t0 <= t1; i++) {
        vec2 a = pt[i], e = norm(pt[(i + 1) % np] - a), n{e.y, -e.x};
        float p = (ox - a.x) * n.x + (oz - a.y) * n.y, q = d.x * n.x + d.z * n.y;
        if (fabsf(q) < 1e-7f) {
          if (p > 0) return best;
        } else if (q < 0)
          t0 = std::max(t0, -p / q);
        else
          t1 = std::min(t1, -p / q);
      }
      return t0 <= t1 && t0 < best ? t0 : best;
    }
    float u = ox * cs + oz * sn, v = -ox * sn + oz * cs, du = d.x * cs + d.z * sn, dv = -d.x * sn + d.z * cs, h = t == SOL_CYL ? hx : hz;
    slab(u, du, -hx, hx);
    slab(v, dv, -h, h);
    if (t0 > t1 || t0 >= best) return best;
    if (t == SOL_WEDGE || t == SOL_QUARTER) {
      for (int i = 0; i <= 12; i++) {
        float q = lerp(t0, t1, i / 12.f);
        if (o.y + d.y * q < top(u + du * q) - .02f) return std::min(best, q);
      }
      return best;
    }
    return t0;
  }
};
struct Rail {
  std::vector<vec3> p;
  std::vector<float> d;
  bool closed = false;
  int surf = SF_METAL;
  const char *name = nullptr;
  float total = 0;
  int side = 0;
  float in = .3f;  // side: which side (+1 right of p0->p1) has a top surface; in: how far onto it the edge still catches a board
  bool gap(size_t i) const { return p[i - 1].y < -1e5f || p[i].y < -1e5f; }  // nothing between these points any more: that stretch lies in rubble
  bool lost(float s) const {
    size_t i = 1;
    while (i + 1 < p.size() && d[i] < s) i++;
    return i < p.size() && gap(i);
  }
  void finish() {
    if (closed) p.push_back(p[0]);
    d.assign(p.size(), 0);
    for (size_t i = 1; i < p.size(); i++) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
    total = d.back();
  }
  vec3 at(float s, vec3 *dir = nullptr) const {
    if (closed) {
      s = fmodf(s, total);
      if (s < 0) s += total;
    } else
      s = clampf(s, 0, total);
    size_t i = 1;
    while (i + 1 < p.size() && d[i] < s) i++;
    vec3 v = p[i] - p[i - 1];
    float L = d[i] - d[i - 1];
    if (dir) *dir = norm(v);
    return p[i - 1] + v * (L > 0 ? (s - d[i - 1]) / L : 0);
  }
};
struct Ground {
  float y;
  vec3 n;
  int surf;
  int id;
};  // id: solid index, or -1 for the land itself
struct Emitter {
  int kind;
  vec3 p;
  int prop = -1;  // what it belongs to and falls with, as Solid::prop
};  // 0 hydrant, 1 fountain, 2 steam, 3 food cart smoke, 4 plain fountain plume, 5 lantern, 6 street lamp bulb, 10 up: water.h
struct Shop {
  const char *name, *sub;
  unsigned bg, fg, trim;
  const char *font;
  int awning;
  const char *neon;
  unsigned neonCol;
};

// Street furniture that repeats is drawn as instances and can be knocked flying. The prototypes are built at the origin, facing +x, once at start-up.
enum PropKind {
  PR_LAMP,
  PR_SIGNAL,
  PR_HYDRANT,
  PR_MAILBOX,
  PR_NEWSBOX,
  PR_TRASH,
  PR_PHONE,
  PR_METER,
  PR_CONE,
  PR_SAWHORSE,
  PR_BENCH,
  PR_TREE_A,
  PR_TREE_B,
  PR_TREE_C,
  PR_SHELTER,
  PR_DUMPSTER,
  PR_JERSEY,
  PR_BIKERACK,
  PR_HOTDOG,
  PR_AFRAME,
  PR_GARBAGE,
  PR_SIGNPOST,
  PR_SIGNAL_B,
  PR_SIGPOLE,
  PR_NEWS2,
  PR_NEWS3,
  PR_NEWS4,
  PR_SHED,
  PR_NEWSSTAND,
  PR_CART,
  PR_PLANTER,
  PR_TOLLARM,
  PR_BUSPOLE,
  PR_YARD,  // young trees on lawns, six of them: three heights in two colours
  PR_YARD_END = PR_YARD + 5,
  PR_BIG,  // grown trees, five colours: only something heavy or very fast brings one down
  PR_BIG_END = PR_BIG + 4,
  PR_TALL,  // old ones, two of 17 m and two of 21 m
  PR_TALL_END = PR_TALL + 3,
  PR_NAMEPOST,  // street names at a corner; what is on it hangs on the prop's tag
  PR_LAWNSIGN,
  PR_FENCE,  // a panel along x: boards, grey boards, chain link, hedge
  PR_FENCE_END = PR_FENCE + 3,
  PR_BRICKS,  // some of a wall, still in their mortar
  PR_PUMP,    // petrol. See burst()
  PR_POSTTOP,  // street light of the newer suburbs
  PR_POLE,     // wooden, with the wires of Kit::townWires
  PR_POLELAMP,
  PR_STOP,
  PR_YIELD,
  PR_RACK1,  // a bike rack with one left in it, and an empty one
  PR_RACK0,
  PR_FORSALE,  // on the lawn of a house, see kit_homes.inc
  PR_FENCE3,   // chain link three metres high, round courts
  PR_NET,      // a fifth of a tennis net, along x
  PR_LAMP2,    // light with two arms, on a median
  PR_LAMPG,    // and the usual one outside down town: pale grey
  PR_SHELTER_B,  // bus shelter down town: black, with a hipped roof
  PR_POLE_NEW,   // pale wood, one crossarm
  PR_POLELAMP_NEW,
  PR_POLE_MAIN,  // and of a main road: taller, two crossarms
  PR_POLELAMP_MAIN,
  PR_SPRUCE,   // green all year: high, young, and a cedar like a column
  PR_SPRUCE_S,
  PR_CEDAR,
  PR_LOTLIGHT,  // on parking lots
  PR_DRUM,     // orange, of road works
  PR_DEADEND,  // where a road leaves the map, see kit_dead_end.inc: signs, a board on two posts, striped barricades
  PR_NOEXIT,
  PR_SHUTAHEAD,
  PR_MAX40,
  PR_SHUT,
  PR_BARRIER,
  PR_BARRIER_OLD,
  PR_ROADSIGN,  // any of the signs of kit_signs.inc: which one is its tag
  PR_PRICE,   // what a litre costs, on two steel posts: all of it hangs on the tag, as with the two below
  PR_BOARD,   // the shops of a plaza, on posts at the road
  PR_BOARD_S,
  PR_BB_FRAME,  // billboards: low on wooden posts, on one steel mast, a screen on a mast. See kit_ads.inc
  PR_BB_POLE,
  PR_BB_DIGITAL,
  PR_FLEX,  // white post of plastic beside a bicycle lane
  PR_BAGS,  // at the kerb on collection day, see Kit::townCollection: bags, the blue box, the green bin, a can
  PR_BLUEBOX,
  PR_GREENBIN,
  PR_CAN,
  PR_BEAVER,  // iron panel of the fence round the cathedral lawn, on its stone foot, see kit_odd.inc
  PR_LEDGE,   // a stretch of a low wall, drawn with its tile and broken by what is heavy, see Kit::townLedges
  PR_DISPLAY, PR_RACK, PR_DENIM, PR_STOCK, PR_SHOWCASE, PR_LOUNGE, PR_DINING, PR_KIOSK, PR_SHOES, PR_BOOKS, PR_CARE, PR_PHONES, PR_FOLDED, PR_KITCHEN, PR_CAFE, PR_GRILLE,
  PR_ENTRY, PR_SHEER,
  PR_VINYL, PR_IRON, PR_PICKET, PR_SLATS,
  PR_WICKET, PR_WIDE = PR_WICKET + 9, PR_ENDPOST = PR_WIDE + 9, PR_LASTPOST = PR_ENDPOST + 8,
  PR_SHOPDOOR,
  PR_CRUSHED,  // a hedge that was run flat. At the end: other games are told of props by these numbers
  PR_COUNT
};
static inline bool isFence(int k) {
  return (k >= PR_FENCE && k <= PR_FENCE_END) || k == PR_FENCE3 || (k >= PR_VINYL && k <= PR_LASTPOST);
}
static inline bool stretches(int k) { return isFence(k) || k == PR_BEAVER; }  // along x to fit its place, and slopes with the ground
static inline bool isPole(int k) { return k == PR_POLE || k == PR_POLELAMP || (k >= PR_POLE_NEW && k <= PR_POLELAMP_MAIN); }
static inline bool isSignal(int k) { return k == PR_SIGNAL || k == PR_SIGNAL_B || k == PR_SIGPOLE; }
static inline bool isPoleLamp(int k) { return k == PR_POLELAMP || k == PR_POLELAMP_NEW || k == PR_POLELAMP_MAIN; }
static int gBeamThin = 0;  // of the four samples of a pixel so many are left out of him and what he drives, see beam.h
static bool gBehind = false;  // there is a mirror to look into: what lies behind the camera is seen as well
struct Prop {
  int kind;
  vec3 p;
  float yaw;
  bool broken = false;
  float brokenAt = 0;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0;
  uint32_t tag = 0;  // what is written on this one, see Kit::tagged(); it falls with it
  int ledge = -1;    // PR_LEDGE: its place in Kit::ledges
  int hurt = 0;      // a noise wall: heavy blows so far, the second fells it
  float hurtAt = -9;
  int own = -1;      // mesh of that, in World::own
  vec2 size{1, 1};   // fences stretch along x, trees across and up, see Kit::stand()
  vec2 lean{0, 0};   // tree lean per metre up, or rise to the right end of a fence in x, paired leaf in y
  bool tall() const { return kind == PR_LEDGE && size.y > 1.5f; }  // a panel of a noise wall
  bool down() const { return broken && gTime >= brokenAt; }  // in the picture: a replay shows it standing until it is hit
};
struct PropDef {
  const char *name;
  float mass, r, h;
  bool solid;
};  // mass in kg; 0 = will not move. r, h: rough radius and height
static constexpr PropDef PROPS[] = {{"LAMP POST", 90, .12f, 7.2f, true}, {"SIGNAL", 120, .14f, 5, true},     {"HYDRANT", 80, .2f, .8f, true},
                                        {"MAILBOX", 70, .3f, 1.3f, true},    {"NEWS BOX", 28, .28f, 1.1f, true}, {"TRASH CAN", 18, .33f, .95f, true},
                                        {"PAY PHONE", 60, .4f, 2.1f, true},  {"METER", 14, .08f, 1.4f, true},    {"CONE", 3, .18f, .7f, true},
                                        {"BARRICADE", 12, .6f, 1.1f, true},  {"BENCH", 55, .9f, .9f, true},      {"TREE", 170, .2f, 7, true},
                                        {"TREE", 170, .2f, 7, true},           {"TREE", 170, .2f, 7, true},          {"BUS SHELTER", 320, 1.8f, 2.6f, true},
                                        {"DUMPSTER", 400, 1.2f, 1.4f, true}, {"BARRIER", 0, 2, .85f, true},      {"BIKE RACK", 40, 1, .9f, true},
                                        {"FOOD CART", 180, 1, 2.2f, true},   {"SIGN BOARD", 9, .4f, 1, true},    {"GARBAGE", 20, .6f, .6f, false},
                                        {"SIGN POST", 16, .06f, 2.6f, true}, {"SIGNAL", 120, .14f, 5, true},     {"SIGNAL", 70, .1f, 3.6f, true},
                                        {"NEWS BOX", 28, .28f, 1.1f, true},  {"NEWS BOX", 28, .28f, 1.1f, true}, {"NEWS BOX", 28, .28f, 1.1f, true},
                                        {"SCAFFOLD", 160, 1.6f, 3.5f, true}, {"NEWSSTAND", 0, 2, 2.6f, true},    {"FOOD CART", 260, 1.2f, 2.3f, true},
                                        {"PLANTER", 90, .5f, 1.1f, true},    {"TOLL ARM", 9, 1.6f, 1.2f, true},    {"BUS STOP", 14, .06f, 2.75f, true},
                                        {"TREE", 110, .12f, 6.5f, true},     {"TREE", 110, .12f, 6.5f, true},    {"TREE", 170, .14f, 8, true},
                                        {"TREE", 170, .14f, 8, true},        {"TREE", 260, .16f, 9.5f, true},    {"TREE", 260, .16f, 9.5f, true},
                                        {"TREE", 900, .28f, 12.5f, true},   {"TREE", 900, .28f, 12.5f, true},   {"TREE", 900, .28f, 12.5f, true},
                                        {"TREE", 900, .28f, 12.5f, true},   {"TREE", 900, .28f, 12.5f, true},
                                        {"TREE", 2400, .38f, 17, true},     {"TREE", 2400, .36f, 17, true},     {"TREE", 4200, .50f, 21, true}, {"TREE", 4200, .47f, 21, true},
                                        {"STREET SIGN", 15, .05f, 3.05f, true},
                                        {"LAWN SIGN", 18, .85f, 1.5f, true},
                                        {"FENCE", 38, 1.2f, 1.8f, true},    {"FENCE", 38, 1.2f, 1.8f, true},    {"FENCE", 24, 1.2f, 1.7f, true},
                                        {"HEDGE", 60, 1.2f, 1.45f, true},   {"BRICKS", 40, .26f, .3f, false},  {"GAS PUMP", 190, .34f, 1.75f, true},
                                        {"LAMP POST", 60, .1f, 6, true}, {"HYDRO POLE", 420, .17f, 11.2f, true}, {"HYDRO POLE", 440, .17f, 11.2f, true},
                                        {"STOP SIGN", 14, .05f, 2.9f, true}, {"YIELD SIGN", 14, .05f, 2.9f, true},
                                        {"BIKE RACK", 40, 1, .9f, true}, {"BIKE RACK", 40, 1, .9f, true}, {"FOR SALE SIGN", 11, .5f, 1.6f, true},
                                        {"FENCE", 40, 1.2f, 3, true}, {"NET", 6, 1.28f, 1, true}, {"LAMP POST", 110, .12f, 9, true}, {"LAMP POST", 90, .12f, 9, true},
                                        {"BUS SHELTER", 320, 1.8f, 2.9f, true},
                                        {"HYDRO POLE", 420, .17f, 11.2f, true}, {"HYDRO POLE", 440, .17f, 11.2f, true}, {"HYDRO POLE", 520, .18f, 13, true}, {"HYDRO POLE", 540, .18f, 13, true},
                                        {"TREE", 900, .2f, 13, true}, {"TREE", 110, .12f, 6, true}, {"TREE", 60, .1f, 4, true}, {"LIGHT POLE", 130, .3f, 9, true}, {"DRUM", 9, .29f, 1, true},
                                        {"ROAD SIGN", 14, .05f, 2.8f, true}, {"ROAD SIGN", 14, .05f, 2.8f, true}, {"ROAD SIGN", 14, .05f, 2.8f, true}, {"ROAD SIGN", 14, .05f, 2.8f, true},
                                        {"ROAD SIGN", 16, .9f, 2.2f, true}, {"BARRICADE", 12, 1.2f, 1.7f, true}, {"BARRICADE", 10, 1.2f, 1.5f, true},
                                        {"ROAD SIGN", 14, .05f, 2.7f, true}, {"PRICE SIGN", 420, 1, 6.3f, true}, {"PLAZA SIGN", 520, 1.5f, 5.5f, true}, {"PLAZA SIGN", 260, .85f, 3, true},
                                        {"BILLBOARD", 900, 2.6f, 5.9f, true}, {"BILLBOARD", 5200, .9f, 9.4f, true}, {"BILLBOARD", 6000, .9f, 9.4f, true}, {"POST", 2, .05f, .9f, true},
                                        {"GARBAGE", 14, .4f, .6f, true}, {"BLUE BOX", 7, .3f, .45f, true}, {"GREEN BIN", 9, .22f, .55f, true}, {"TRASH CAN", 12, .27f, .75f, true},
                                        {"FENCE", 48, 1.2f, 1.42f, true}, {"WALL", 900, 1.2f, .5f, true},
                                        {"SHOP WINDOW", 25, .72f, 3, true}, {"CLOTHES RACK", 30, .78f, 1.5f, true}, {"CLOTHES RACK", 34, .78f, 1.5f, true}, {"SHELF", 95, .94f, 1.8f, true},
                                        {"DISPLAY CASE", 62, .84f, 1, true}, {"SOFA", 56, .95f, .85f, true}, {"TABLE", 32, .85f, .84f, true}, {"KIOSK", 125, 1.3f, 2.25f, true}, {"SHOE RACK", 42, .94f, 1.78f, true},
                                        {"BOOKS", 140, .94f, 1.78f, true}, {"BOTTLES", 71, .94f, 1.78f, true}, {"PHONES", 50, .94f, 1.08f, true},
                                        {"FOLDED CLOTHES", 42, .94f, 1.14f, true}, {"POTS", 42, .94f, 1.13f, true}, {"CAFE TABLE", 32, .85f, .84f, true}, {"GRILLE", 0, 1, 3, true},
                                        {"DOOR", 0, .65f, 2.4f, true}, {"CURTAIN", 0, 1.74f, 2.1f, false},
                                        {"FENCE", 28, 1.2f, 1.8f, true}, {"FENCE", 32, 1.2f, 1.4f, true}, {"FENCE", 15, 1.2f, 1, true}, {"FENCE", 40, 1.2f, 1.8f, true},
                                        {"GATE", 21, .62f, 1.8f, true}, {"GATE", 21, .62f, 1.8f, true}, {"GATE", 15, .62f, 1.7f, true}, {"GATE", 17, .62f, 1.4f, true}, {"GATE", 26, .62f, 3, true}, {"GATE", 16, .62f, 1.8f, true}, {"GATE", 20, .62f, 1.4f, true}, {"GATE", 12, .62f, 1, true}, {"GATE", 22, .62f, 1.8f, true},
                                        {"GATE", 38, 1.16f, 1.8f, true}, {"GATE", 38, 1.16f, 1.8f, true}, {"GATE", 24, 1.16f, 1.7f, true}, {"GATE", 26, 1.16f, 1.4f, true}, {"GATE", 40, 1.16f, 3, true}, {"GATE", 25, 1.16f, 1.8f, true}, {"GATE", 34, 1.16f, 1.4f, true}, {"GATE", 20, 1.16f, 1, true}, {"GATE", 41, 1.16f, 1.8f, true},
                                        {"POST", 13, .055f, 1.88f, true}, {"POST", 13, .055f, 1.88f, true}, {"POST", 9, .055f, 1.76f, true}, {"POST", 10, .055f, 1.5f, true}, {"POST", 14, .055f, 3.06f, true}, {"POST", 10, .064f, 1.84f, true}, {"POST", 11, .055f, 1.47f, true}, {"POST", 7, .055f, 1.1f, true}, {"POST", 13, .055f, 1.88f, true},
                                        {"DOOR", 0, .65f, 2.31f, true}, {"HEDGE", 0, 1.2f, .34f, false}};

static constexpr bool propIs(int kind, const char *name) {
  const char *a = PROPS[kind].name;
  while (*a && *a == *name) a++, name++;
  return *a == *name;
}
static_assert(sizeof PROPS / sizeof *PROPS == PR_COUNT, "one row for each kind of prop");
static_assert(propIs(PR_TOLLARM, "TOLL ARM") && propIs(PR_TALL_END, "TREE") && propIs(PR_NAMEPOST, "STREET SIGN") && propIs(PR_BRICKS, "BRICKS") && propIs(PR_NET, "NET") && propIs(PR_DRUM, "DRUM") && propIs(PR_PRICE, "PRICE SIGN") && propIs(PR_BOARD_S, "PLAZA SIGN") &&
                  propIs(PR_BB_FRAME, "BILLBOARD") && propIs(PR_BB_DIGITAL, "BILLBOARD") && propIs(PR_FLEX, "POST"),
              "PROPS goes in the order of PropKind");

namespace RowHouse {
static constexpr float x = -1008.61f, z = 1347.94f, floor = 3.75f;
static vec3 chair(int i) { return {-4.51f, 0, i ? .25f : -1.96f}; }
static float facing(int i) { return i ? -.46f : .46f; }

static bool inside(vec3 p) {
  return p.x > x - 8.08f && p.x < x + 1.43f && p.z > z - 4.04f && p.z < z + 3.52f &&
         (p.x < x - .22f || (p.y < 1 && p.z < z + 3.24f)) && p.y < 4.35f && gTown.file == "london-on";
}
}

struct Kit {
  struct Arcade {
    struct Gate { vec3 p, out; bool freight; Mall::Hours hours; };
    const Mall *plan;
    int house;
    std::vector<Gate> gates;
  };
  std::vector<Arcade> malls;
  Mesh mesh, glass;
  size_t yardPostStart = 0;  // from here on the post keeps its width when fitting a short bay
  struct Cable {  // one wire or transformer of townWires(), which falls with its pole: see wires.h
    vec2 a, b;        // feet of its poles
    vec3 from, to;
    float sag, r;
    bool house, can, hot, lead;  // to an eave and no second pole; a transformer; carries current at the top; the one that is heard
    uint32_t v0, nv;             // its corners in overhead
    bool grounded = false;       // guy or riser, fixed at its foot
  };
  struct Ledge {  // a stretch of a low wall that falls by itself
    vec3 a, b;       // its ends, on the ground
    float h;
    int look, sol, nsol, rail, p0, p1;  // look: colour; rail: first of its two, and which points of them are its own
    uint32_t v0, nv;                    // its corners in walls
  };
  Mesh walls;
  std::vector<Ledge> ledges;
  Mesh overhead;
  std::vector<Cable> overheads;
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  std::vector<Prop> props;
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;

  // ---- collision ----
  int solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya, float yb, int surf, bool thin = false) {
    Solid s;
    s.t = t;
    s.cx = c.x;
    s.cz = c.z;
    s.hx = h.x;
    s.hz = h.z;
    s.cs = cosf(yaw);
    s.sn = sinf(yaw);
    s.y0 = y0;
    s.ya = ya;
    s.yb = yb;
    s.surf = surf;
    s.thin = thin;
    float w = 2 * h.x, H = yb - ya;
    s.R = t == SOL_QUARTER ? (w * w + H * H) / (2 * H) : 0;
    sol.push_back(s);
    return (int)sol.size() - 1;
  }
  int solidBox(vec3 lo, vec3 hi, int surf, bool thin = false) {
    vec3 c = (lo + hi) * .5f;
    return solid(SOL_BOX, c, (hi - lo) * .5f, 0, lo.y, hi.y, hi.y, surf, thin);
  }
  // Prism over a convex outline on the map (x, z), any winding, up to six corners.
  int solidPoly(const Poly &p, float y0, float y1, int surf, bool thin = false) {
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    vec2 c = (lo + hi) * .5f;
    int i = solid(SOL_POLY, {c.x, 0, c.y}, {(hi.x - lo.x) * .5f, 0, (hi.y - lo.y) * .5f}, 0, y0, y1, y1, surf, thin);
    Solid &s = sol[i];
    s.np = std::min(6, (int)p.size());
    bool rev = polyArea(p) < 0;
    for (int k = 0; k < s.np; k++) s.pt[k] = p[rev ? s.np - 1 - k : k] - c;
    return i;
  }
  // While a tile is being built only its own solids and the land exist.
  Ground ground(float x, float z, float yMax) const {
    Ground g{terrainY(x, z), {0, 1, 0}, SF_ASPHALT, -1};
    for (size_t i = 0; i < sol.size(); i++) {
      const Solid &s = sol[i];
      float u, v;
      if (!s.local(x, z, u, v)) continue;
      float y = s.top(u);
      if (y <= yMax && y > g.y) {
        g.y = y;
        g.surf = s.surf;
        g.id = (int)i;
      }
    }
    return g;
  }
  Rail &rail(std::vector<vec3> p, int surf, const char *name, bool closed = false) {
    Rail r;
    r.p = std::move(p);
    r.surf = surf;
    r.name = name;
    r.closed = closed;
    r.finish();
    rails.push_back(r);
    return rails.back();
  }

  void edges() {  // work out which rails are the edge of a ledge, and how wide its top is
    for (Rail &q : rails) {
      vec3 d, c = q.at(q.total * .45f, &d), s = norm(cross(d, vec3{0, 1, 0}));
      float w[2] = {0, 0};
      for (int k = 0; k < 2; k++)
        for (float x = .06f; x < 3; x += .06f) {
          vec3 p = c + s * (k ? -x : x);
          if (fabsf(ground(p.x, p.z, c.y + .08f).y - c.y) > .09f) break;
          w[k] = x;
        }
      q.side = w[0] < .05f && w[1] < .05f ? 0 : w[0] > w[1] ? 1 : -1;
      float t = std::max(w[0], w[1]);
      q.in = t < 1.15f ? std::max(.3f, t * .5f + .06f) : .3f;
    }
  }
  // Lifts fixtures out of the pavement and drops the ones that ended up inside a wall, under a low deck or on top of their double.
  void settle() {
    std::vector<Prop> keep;
    for (Prop &q : props) {
      if (q.kind == PR_LEDGE || stretches(q.kind)) {  // thousands, and put where nothing stands
        keep.push_back(q);
        continue;
      }
      const float h = PROPS[q.kind].h;
      const bool tree = (q.kind >= PR_TREE_A && q.kind <= PR_TREE_C) || (q.kind >= PR_YARD && q.kind <= PR_TALL_END) || (q.kind >= PR_SPRUCE && q.kind <= PR_CEDAR), tall = tree || q.kind == PR_LOTLIGHT || q.kind == PR_LAMP || q.kind == PR_LAMP2 || q.kind == PR_LAMPG || q.kind == PR_POSTTOP || isPole(q.kind);
      bool bad = false;
      float u, v, y = terrainY(q.p.x, q.p.z);
      if (q.kind != PR_SHED && q.kind != PR_TOLLARM) {
        for (const Solid &s : sol) {
          if (!s.local(q.p.x, q.p.z, u, v)) continue;
          float t = s.top(u);
          if (t < q.p.y + .35f)
            y = std::max(y, t);
          else if (s.y0 < q.p.y + .6f && t > q.p.y + .7f)
            bad = true;
          else if (tall && s.y0 > q.p.y + .8f && s.y0 < q.p.y + h - .3f)
            bad = true;
        }
        if (y > q.p.y + .02f && !tree) q.p.y = y;
      }
      for (const Prop &o : keep)
        if (o.kind == q.kind && len(o.p - q.p) < .4f) bad = true;
      if (!bad) keep.push_back(q);
    }
    props.swap(keep);
  }

  // ---- small building blocks ----
  MB mb() { return MB(&mesh); }
  void slab(vec3 lo, vec3 hi, Finish s, int surf, bool thin = false) {
    MB m = mb();
    m.st = s;
    m.bbox(lo, hi);
    solidBox(lo, hi, surf, thin);
  }
  // Axis-aligned ledge: chamfered block whose long top edges can be ground.
  void ledge(vec3 lo, vec3 hi, Finish s, int surf, const char *name, Finish cap, bool capMetal = true) {
    MB m = mb();
    m.st = s;
    m.bbox(lo, {hi.x, hi.y - .06f, hi.z});
    m.st = cap;
    m.bbox({lo.x - .03f, hi.y - .06f, lo.z - .03f}, {hi.x + .03f, hi.y, hi.z + .03f});
    solidBox(lo, hi, surf, hi.y - lo.y < 1.2f);
    int e = capMetal ? SF_METAL : SF_CONCRETE;
    float y = hi.y;
    if (hi.x - lo.x >= hi.z - lo.z) {
      rail({{lo.x, y, lo.z}, {hi.x, y, lo.z}}, e, name);
      rail({{lo.x, y, hi.z}, {hi.x, y, hi.z}}, e, name);
    } else {
      rail({{lo.x, y, lo.z}, {lo.x, y, hi.z}}, e, name);
      rail({{hi.x, y, lo.z}, {hi.x, y, hi.z}}, e, name);
    }
  }
  void pipeRail(vec3 a, vec3 b, float r, Finish s, const char *name, float postEvery, bool square = false) {
    MB m = mb();
    m.st = s;
    vec3 d = norm(b - a);
    if (square) {
      mat4 X = mTrans((a + b) * .5f - vec3{0, r, 0}) * mQuat(qbasis(d, {0, 1, 0}));
      m.X = X;
      m.box({0, 0, 0}, {len(b - a) * .5f, r, r * 1.2f});
      m.X = mat4();
    } else {
      m.cyl(a - vec3{0, r, 0}, b - vec3{0, r, 0}, r, r, 10);
      m.ball(a - vec3{0, r, 0}, {r, r, r}, 10, 6);
      m.ball(b - vec3{0, r, 0}, {r, r, r}, 10, 6);
    }
    int n = std::max(1, (int)(len(b - a) / postEvery));
    for (int i = 0; i <= n; i++) {
      vec3 q = lerp(a + d * .15f, b - d * .15f, (float)i / n);
      float gy = ground(q.x, q.z, q.y - .1f).y;
      m.cyl({q.x, gy, q.z}, {q.x, q.y - r, q.z}, r * .85f, r * .85f, 8, false);
      m.cyl({q.x, gy, q.z}, {q.x, gy + .015f, q.z}, r * 2.4f, r * 2.4f, 10);
    }
    rail({a, b}, SF_METAL, name);
  }
  void sign(vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}, bool opaque = false) {
    MB m = mb();
    m.st = S(tint, M_SIGN, .55f, emis, opaque ? 1 : 0);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }

  // A fixture that can be hit: drawn as an instance of its prototype. y is the ground it stands on.
  void prop(int kind, vec3 p, float yaw = 0, uint32_t tag = 0) {
    if (!gTown.on && underDeck(p, PROPS[kind].h)) return;  // the Manhattan viaduct
    Prop q;
    q.kind = kind;
    q.p = p;
    q.yaw = yaw;
    q.tag = tag;
    props.push_back(q);
  }

#include "kit_trees.inc"
#include "kit_props.inc"
#include "kit_vehicles.inc"
#include "kit_buildings.inc"
#include "kit_party_block.inc"
#include "kit_city.inc"
#include "kit_fences.inc"
#include "kit_party_surroundings.inc"
#include "kit_west_side.inc"
#include "kit_east_side.inc"
#include "kit_river_bridge.inc"
#include "kit_jersey.inc"
#include "kit_grid.inc"
#include "kit_town.inc"
#include "kit_yards.inc"
#include "kit_docks.inc"
#include "kit_styles.inc"
#include "kit_house_parts.inc"
#include "kit_signs.inc"
#include "kit_landmarks.inc"
#include "kit_rail.inc"
#include "kit_under.inc"
#include "kit_plant.inc"
#include "kit_casino.inc"
#include "kit_malls.inc"
#include "kit_church.inc"
#include "kit_fronts.inc"
#include "kit_shops.inc"
#include "kit_ground.inc"
#include "kit_parts.inc"
#include "kit_wear.inc"
#include "kit_wreck.inc"
#include "kit_homes.inc"
#include "kit_odd.inc"
#include "kit_remember.inc"
#include "kit_speedway.inc"
#include "kit_water.inc"
#include "kit_sports.inc"
#include "kit_fair.inc"
#include "kit_roadside.inc"
#include "kit_highway.inc"
#include "kit_dead_end.inc"
#include "kit_play.inc"
#include "kit_ads.inc"
#include "kit_garage.inc"
};
