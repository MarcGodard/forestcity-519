#pragma once
// ============================================================================
//  5. THE WORLD
//     The city is cut into tiles. Worker threads build a tile's mesh, solids,
//     grindable edges and props with a Kit; the World keeps the tiles around
//     the player loaded and answers every question about the ground and walls.
// ============================================================================

enum Surf {
  SF_ASPHALT,
  SF_CONCRETE,
  SF_WOOD,
  SF_METAL,
  SF_BRICK,
  SF_GRASS,
  SF_DIRT,
  SF_WATER,
  SF_ICE,
  SF_SNOW,
  SF_PACKED
}; // the last two only for marks and what is thrown up: loose and driven snow,
   // see snow.h
enum SolidType { SOL_BOX, SOL_WEDGE, SOL_QUARTER, SOL_CYL, SOL_POLY };
struct Solid {
  SolidType t;
  float cx, cz, hx, hz, cs, sn, y0, ya, yb, R;
  int surf;
  bool thin;
  uint8_t rim =
      0; // piece of the wall round the speedway (1) or before its pits (2): a
         // car slides along the whole of it, see Contacts::rims()
  bool heap = false; // rubble: no body of its own, the land is so much higher
                     // there, see World::over()
  int prop = -1, np = 0, house = -1; // house: see wreck.h
  int ring = 0; // pieces of one bowl: its platforms are no walls to whoever
                // rides up beside them
  vec2
      pt[6]; // wedge/quarter rise along local +x from ya to yb. poly: convex
             // outline pt[0..np) around (cx, cz), wound so the inside is on the
             // left of each edge in (x, z). prop: index into World::prop, or -1
  void sink();
  float edge(float u, float v, vec2 *n = nullptr) const;

  bool local(float x, float z, float &u, float &v, float pad = 0) const;

  float top(float u, float *slope = nullptr) const;

  vec2 reach() const;

  // half extents on the map
  // Pushes a circle at (x, z) out of the footprint. Returns false when it does
  // not touch.
  bool push(float x, float z, float r, vec2 &w) const;

  // Entry distance of a ray, or best when it misses.
  float hit(vec3 o, vec3 d, float best) const;
};
struct Rail {
  std::vector<vec3> p;
  std::vector<float> d;
  bool closed = false;
  int surf = SF_METAL;
  const char *name = nullptr;
  float total = 0;
  int side = 0;
  float in = .3f; // side: which side (+1 right of p0->p1) has a top surface;
                  // in: how far onto it the edge still catches a board
  bool gap(size_t i) const; // nothing between these points any more: that
                            // stretch lies in rubble
  bool lost(float s) const;

  void finish();

  vec3 at(float s, vec3 *dir = nullptr) const;
};
struct Ground {
  float y;
  vec3 n;
  int surf;
  int id;
}; // id: solid index, or -1 for the land itself
struct Emitter {
  int kind;
  vec3 p;
  int prop = -1; // what it belongs to and falls with, as Solid::prop
}; // 0 hydrant, 1 fountain, 2 steam, 3 food cart smoke, 4 plain fountain plume,
   // 5 lantern, 6 street lamp bulb, 10 up: water.h
struct Shop {
  const char *name, *sub;
  unsigned bg, fg, trim;
  const char *font;
  int awning;
  const char *neon;
  unsigned neonCol;
};

// Street furniture that repeats is drawn as instances and can be knocked
// flying. The prototypes are built at the origin, facing +x, once at start-up.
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
  PR_YARD, // young trees on lawns, six of them: three heights in two colours
  PR_YARD_END = PR_YARD + 5,
  PR_BIG, // grown trees, five colours: only something heavy or very fast brings
          // one down
  PR_BIG_END = PR_BIG + 4,
  PR_TALL, // old ones, two of 17 m and two of 21 m
  PR_TALL_END = PR_TALL + 3,
  PR_NAMEPOST, // street names at a corner; what is on it hangs on the prop's
               // tag
  PR_LAWNSIGN,
  PR_FENCE, // a panel along x: boards, grey boards, chain link, hedge
  PR_FENCE_END = PR_FENCE + 3,
  PR_BRICKS,  // some of a wall, still in their mortar
  PR_PUMP,    // petrol. See burst()
  PR_POSTTOP, // street light of the newer suburbs
  PR_POLE,    // wooden, with the wires of Kit::townWires
  PR_POLELAMP,
  PR_STOP,
  PR_YIELD,
  PR_RACK1, // a bike rack with one left in it, and an empty one
  PR_RACK0,
  PR_FORSALE,   // on the lawn of a house, see kit_homes.inc
  PR_FENCE3,    // chain link three metres high, round courts
  PR_NET,       // a fifth of a tennis net, along x
  PR_LAMP2,     // light with two arms, on a median
  PR_LAMPG,     // and the usual one outside down town: pale grey
  PR_SHELTER_B, // bus shelter down town: black, with a hipped roof
  PR_POLE_NEW,  // hydro pole of pale new wood
  PR_POLELAMP_NEW,
  PR_POLE_MAIN, // and of a main road: taller, two crossarms
  PR_POLELAMP_MAIN,
  PR_SPRUCE, // green all year: high, young, and a cedar like a column
  PR_SPRUCE_S,
  PR_CEDAR,
  PR_LOTLIGHT, // on parking lots
  PR_DRUM,     // orange, of road works
  PR_DEADEND,  // where a road leaves the map, see kit_dead_end.inc: signs, a
               // board on two posts, striped barricades
  PR_NOEXIT,
  PR_SHUTAHEAD,
  PR_MAX40,
  PR_SHUT,
  PR_BARRIER,
  PR_BARRIER_OLD,
  PR_ROADSIGN, // any of the signs of kit_signs.inc: which one is its tag
  PR_PRICE,    // what a litre costs, on two steel posts: all of it hangs on the
               // tag, as with the two below
  PR_BOARD,    // the shops of a plaza, on posts at the road
  PR_BOARD_S,
  PR_BB_FRAME, // billboards: low on wooden posts, on one steel mast, a screen
               // on a mast. See kit_ads.inc
  PR_BB_POLE,
  PR_BB_DIGITAL,
  PR_FLEX, // white post of plastic beside a bicycle lane
  PR_BAGS, // at the kerb on collection day, see Kit::townCollection: bags, the
           // blue box, the green bin, a can
  PR_BLUEBOX,
  PR_GREENBIN,
  PR_CAN,
  PR_BEAVER, // iron panel of the fence round the cathedral lawn, on its stone
             // foot, see kit_odd.inc
  PR_LEDGE,  // a stretch of a low wall, drawn with its tile and broken by what
             // is heavy, see Kit::townLedges
  PR_COUNT
};
bool isPole(int k);
bool isSignal(int k);
bool isPoleLamp(int k);
extern int gBeamThin; // of the four samples of a pixel so many are left out of
                      // him and what he drives, see beam.h
extern bool gBehind;  // there is a mirror to look into: what lies behind the
                      // camera is seen as well
struct Prop {
  int kind;
  vec3 p;
  float yaw;
  bool broken = false;
  float brokenAt = 0;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0;
  uint32_t tag =
      0; // what is written on this one, see Kit::tagged(); it falls with it
  int ledge = -1;  // PR_LEDGE: its place in Kit::ledges
  int own = -1;    // mesh of that, in World::own
  vec2 size{1, 1}; // trees: stretched so much across and up, see Kit::stand()
  vec2 lean{0, 0}; // and how far the top hangs over, a metre up: those on the
                   // bank of a creek reach for the light over the water
  bool
  down() const; // in the picture: a replay shows it standing until it is hit
};
struct PropDef {
  const char *name;
  float mass, r, h;
  bool solid;
}; // mass in kg; 0 = will not move. r, h: rough radius and height
static constexpr PropDef PROPS[] = {{"LAMP POST", 90, .12f, 7.2f, true},
                                    {"SIGNAL", 120, .14f, 5, true},
                                    {"HYDRANT", 80, .2f, .8f, true},
                                    {"MAILBOX", 70, .3f, 1.3f, true},
                                    {"NEWS BOX", 28, .28f, 1.1f, true},
                                    {"TRASH CAN", 18, .33f, .95f, true},
                                    {"PAY PHONE", 60, .4f, 2.1f, true},
                                    {"METER", 14, .08f, 1.4f, true},
                                    {"CONE", 3, .18f, .7f, true},
                                    {"BARRICADE", 12, .6f, 1.1f, true},
                                    {"BENCH", 55, .9f, .9f, true},
                                    {"TREE", 170, .2f, 7, true},
                                    {"TREE", 170, .2f, 7, true},
                                    {"TREE", 170, .2f, 7, true},
                                    {"BUS SHELTER", 320, 1.8f, 2.6f, true},
                                    {"DUMPSTER", 400, 1.2f, 1.4f, true},
                                    {"BARRIER", 0, 2, .85f, true},
                                    {"BIKE RACK", 40, 1, .9f, true},
                                    {"FOOD CART", 180, 1, 2.2f, true},
                                    {"SIGN BOARD", 9, .4f, 1, true},
                                    {"GARBAGE", 20, .6f, .6f, false},
                                    {"SIGN POST", 16, .06f, 2.6f, true},
                                    {"SIGNAL", 120, .14f, 5, true},
                                    {"SIGNAL", 70, .1f, 3.6f, true},
                                    {"NEWS BOX", 28, .28f, 1.1f, true},
                                    {"NEWS BOX", 28, .28f, 1.1f, true},
                                    {"NEWS BOX", 28, .28f, 1.1f, true},
                                    {"SCAFFOLD", 160, 1.6f, 3.5f, true},
                                    {"NEWSSTAND", 0, 2, 2.6f, true},
                                    {"FOOD CART", 260, 1.2f, 2.3f, true},
                                    {"PLANTER", 90, .5f, 1.1f, true},
                                    {"TOLL ARM", 9, 1.6f, 1.2f, true},
                                    {"BUS STOP", 14, .06f, 2.75f, true},
                                    {"TREE", 110, .12f, 6.5f, true},
                                    {"TREE", 110, .12f, 6.5f, true},
                                    {"TREE", 170, .14f, 8, true},
                                    {"TREE", 170, .14f, 8, true},
                                    {"TREE", 260, .16f, 9.5f, true},
                                    {"TREE", 260, .16f, 9.5f, true},
                                    {"TREE", 900, .28f, 12.5f, true},
                                    {"TREE", 900, .28f, 12.5f, true},
                                    {"TREE", 900, .28f, 12.5f, true},
                                    {"TREE", 900, .28f, 12.5f, true},
                                    {"TREE", 900, .28f, 12.5f, true},
                                    {"TREE", 2400, .38f, 17, true},
                                    {"TREE", 2400, .36f, 17, true},
                                    {"TREE", 4200, .50f, 21, true},
                                    {"TREE", 4200, .47f, 21, true},
                                    {"STREET SIGN", 15, .05f, 3.05f, true},
                                    {"LAWN SIGN", 18, .85f, 1.5f, true},
                                    {"FENCE", 38, 1.2f, 1.8f, true},
                                    {"FENCE", 38, 1.2f, 1.8f, true},
                                    {"FENCE", 24, 1.2f, 1.7f, true},
                                    {"HEDGE", 60, 1.2f, 1.45f, true},
                                    {"BRICKS", 40, .26f, .3f, false},
                                    {"GAS PUMP", 190, .34f, 1.75f, true},
                                    {"LAMP POST", 60, .1f, 6, true},
                                    {"HYDRO POLE", 420, .17f, 11.2f, true},
                                    {"HYDRO POLE", 440, .17f, 11.2f, true},
                                    {"STOP SIGN", 14, .05f, 2.9f, true},
                                    {"YIELD SIGN", 14, .05f, 2.9f, true},
                                    {"BIKE RACK", 40, 1, .9f, true},
                                    {"BIKE RACK", 40, 1, .9f, true},
                                    {"FOR SALE SIGN", 11, .5f, 1.6f, true},
                                    {"FENCE", 40, 1.2f, 3, true},
                                    {"NET", 6, 1.28f, 1, true},
                                    {"LAMP POST", 110, .12f, 9, true},
                                    {"LAMP POST", 90, .12f, 9, true},
                                    {"BUS SHELTER", 320, 1.8f, 2.9f, true},
                                    {"HYDRO POLE", 420, .17f, 11.2f, true},
                                    {"HYDRO POLE", 440, .17f, 11.2f, true},
                                    {"HYDRO POLE", 520, .18f, 13, true},
                                    {"HYDRO POLE", 540, .18f, 13, true},
                                    {"TREE", 900, .2f, 13, true},
                                    {"TREE", 110, .12f, 6, true},
                                    {"TREE", 60, .1f, 4, true},
                                    {"LIGHT POLE", 130, .3f, 9, true},
                                    {"DRUM", 9, .29f, 1, true},
                                    {"ROAD SIGN", 14, .05f, 2.8f, true},
                                    {"ROAD SIGN", 14, .05f, 2.8f, true},
                                    {"ROAD SIGN", 14, .05f, 2.8f, true},
                                    {"ROAD SIGN", 14, .05f, 2.8f, true},
                                    {"ROAD SIGN", 16, .9f, 2.2f, true},
                                    {"BARRICADE", 12, 1.2f, 1.7f, true},
                                    {"BARRICADE", 10, 1.2f, 1.5f, true},
                                    {"ROAD SIGN", 14, .05f, 2.7f, true},
                                    {"PRICE SIGN", 420, 1, 6.3f, true},
                                    {"PLAZA SIGN", 520, 1.5f, 5.5f, true},
                                    {"PLAZA SIGN", 260, .85f, 3, true},
                                    {"BILLBOARD", 900, 2.6f, 5.9f, true},
                                    {"BILLBOARD", 5200, .9f, 9.4f, true},
                                    {"BILLBOARD", 6000, .9f, 9.4f, true},
                                    {"POST", 2, .05f, .9f, true},
                                    {"GARBAGE", 14, .4f, .6f, true},
                                    {"BLUE BOX", 7, .3f, .45f, true},
                                    {"GREEN BIN", 9, .22f, .55f, true},
                                    {"TRASH CAN", 12, .27f, .75f, true},
                                    {"FENCE", 48, 1.2f, 1.42f, true},
                                    {"WALL", 900, 1.2f, .5f, true}};

static constexpr bool propIs(int kind, const char *name) {
  const char *a = PROPS[kind].name;
  while (*a && *a == *name)
    a++, name++;
  return *a == *name;
}
static_assert(sizeof PROPS / sizeof *PROPS == PR_COUNT,
              "one row for each kind of prop");
static_assert(propIs(PR_TOLLARM, "TOLL ARM") && propIs(PR_TALL_END, "TREE") &&
                  propIs(PR_NAMEPOST, "STREET SIGN") &&
                  propIs(PR_BRICKS, "BRICKS") && propIs(PR_NET, "NET") &&
                  propIs(PR_DRUM, "DRUM") && propIs(PR_PRICE, "PRICE SIGN") &&
                  propIs(PR_BOARD_S, "PLAZA SIGN") &&
                  propIs(PR_BB_FRAME, "BILLBOARD") &&
                  propIs(PR_BB_DIGITAL, "BILLBOARD") && propIs(PR_FLEX, "POST"),
              "PROPS goes in the order of PropKind");

struct Kit {
  Mesh mesh, glass;
  struct Cable { // one wire or transformer of townWires(), which falls with its
                 // pole: see wires.h
    vec2 a, b;   // feet of its poles
    vec3 from, to;
    float sag, r;
    bool house, can, hot,
        lead; // to an eave and no second pole; a transformer; carries current
              // at the top; the one that is heard
    uint32_t v0, nv; // its corners in overhead
  };
  struct Ledge { // a stretch of a low wall that falls by itself
    vec3 a, b;   // its ends, on the ground
    float h;
    int look, sol, nsol, rail, p0, p1; // look: colour; rail: first of its two,
                                       // and which points of them are its own
    uint32_t v0, nv;                   // its corners in walls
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
  int solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya,
            float yb, int surf, bool thin = false);

  int solidBox(vec3 lo, vec3 hi, int surf, bool thin = false);

  // Prism over a convex outline on the map (x, z), any winding, up to six
  // corners.
  int solidPoly(const Poly &p, float y0, float y1, int surf, bool thin = false);

  // While a tile is being built only its own solids and the land exist.
  Ground ground(float x, float z, float yMax) const;

  Rail &rail(std::vector<vec3> p, int surf, const char *name,
             bool closed = false);

  void edges();

  // Lifts fixtures out of the pavement and drops the ones that ended up inside
  // a wall, under a low deck or on top of their double.
  void settle();

  // ---- small building blocks ----
  MB mb();
  void slab(vec3 lo, vec3 hi, Finish s, int surf, bool thin = false);

  // Axis-aligned ledge: chamfered block whose long top edges can be ground.
  void ledge(vec3 lo, vec3 hi, Finish s, int surf, const char *name, Finish cap,
             bool capMetal = true);

  void pipeRail(vec3 a, vec3 b, float r, Finish s, const char *name,
                float postEvery, bool square = false);

  void sign(vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0,
            vec3 tint = {1, 1, 1}, bool opaque = false);

  // A fixture that can be hit: drawn as an instance of its prototype. y is the
  // ground it stands on.
  void prop(int kind, vec3 p, float yaw = 0, uint32_t tag = 0);

#include "kit_ads.inc"
#include "kit_buildings.inc"
#include "kit_casino.inc"
#include "kit_church.inc"
#include "kit_city.inc"
#include "kit_dead_end.inc"
#include "kit_docks.inc"
#include "kit_east_side.inc"
#include "kit_fair.inc"
#include "kit_fronts.inc"
#include "kit_garage.inc"
#include "kit_ground.inc"
#include "kit_highway.inc"
#include "kit_homes.inc"
#include "kit_house_parts.inc"
#include "kit_jersey.inc"
#include "kit_landmarks.inc"
#include "kit_odd.inc"
#include "kit_parts.inc"
#include "kit_party_block.inc"
#include "kit_party_surroundings.inc"
#include "kit_plant.inc"
#include "kit_play.inc"
#include "kit_props.inc"
#include "kit_rail.inc"
#include "kit_remember.inc"
#include "kit_river_bridge.inc"
#include "kit_roadside.inc"
#include "kit_shops.inc"
#include "kit_signs.inc"
#include "kit_speedway.inc"
#include "kit_sports.inc"
#include "kit_styles.inc"
#include "kit_town.inc"
#include "kit_trees.inc"
#include "kit_under.inc"
#include "kit_vehicles.inc"
#include "kit_water.inc"
#include "kit_wear.inc"
#include "kit_west_side.inc"
#include "kit_wreck.inc"
#include "kit_yards.inc"
};
