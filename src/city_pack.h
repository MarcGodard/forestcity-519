#pragma once
// ============================================================================
//  4a. CITY PACKS
//     A real city from cities/<name>.city, made by tools/city_bake.py out of
//     OpenStreetMap. Without one the built-in New York is used: gTown.on says
//     which. Whatever asks the map for land, water or districts asks here
//     first. Nothing below knows any particular city.
// ============================================================================
#include <dirent.h>
#include <zlib.h>
#undef FAR // zlib leaves it behind

static const float CURB = .14f;
enum TownClass : uint8_t {
  TC_ROAD,
  TC_WALK,
  TC_GRASS,
  TC_LOT,
  TC_WATER,
  TC_WOOD,
  TC_FARM,
  TC_SAND,
  TC_YARD,
  TC_PITCH,
  TC_DECK,
  TC_PATH,
  TC_PAVED,
  TC_APRON,
  TC_GRAVEL,
  TC_BANK,
  TC_SETT,
  TC_SOFFIT,
  TC_HARD,
  TC_N
}; // soffit: underside of a deck, only to look at. hard: shoulder of a highway,
   // not in the pack, see highway.h
enum TownBuilding {
  TB_HOUSE,
  TB_SHED,
  TB_ROW,
  TB_OFFICE,
  TB_FLATS,
  TB_STORE,
  TB_PLANT,
  TB_CIVIC,
  TB_CHURCH,
  TB_CANOPY,
  TB_GLASS,
  TB_PARKADE,
  TB_STATION,
  TB_POLICE
};

struct TownRoad {
  int name, rank, fwd, back, flags;
  float hw, mid, spd; // mid: metres between the two directions, a lane to turn
                      // from; below 0: a median with kerbs
  int n0, n1;
  bool low = false;  // passes a bridge that a truck does not fit under
  bool dips = false; // goes down into a cut, see underpass.h
  bool atop = false; // crosses one on its lid, or on a bridge that begins on
                     // top of a wall
  bool twin = false; // one way, and the other way is another road right beside
                     // it on the left
  bool yellow = false; // painted so on its left: twin, and what runs on from it
  std::vector<vec3> p; // y: above the ground, see Town::up()
  // What a direction (0 with p, 1 against it) has lanes for besides going on,
  // where OpenStreetMap says so: how many from the left, from the right, and is
  // the one in the middle its own to turn left from? All 0: not known.
  uint8_t left[2] = {0, 0}, right[2] = {0, 0};
  bool bay[2] = {false, false};
  struct Bike {
    float w = 0,
          gap = 0; // of the lane, and of what lies between it and the cars
    int kind = 0;  // 0 none, 1 a white line, 2 a painted buffer, 3 posts
    bool green = false;
  } bike[2];                     // at the kerb: right and left of p
  std::vector<int16_t> walks[2]; // right and left, in decimetres. The last step
                                 // lasts to the end.
  float walk(int side, float s) const;

  // Metres next to the kerb that are not for cars.
  float taken(int side) const;
  // Half the width that cars have, as cars() in tools/city_bikes.py. Between
  // two directions the line stays where it is and the narrower side counts for
  // both; on a road one way they have all the rest, and its middle moves.
  float cars() const;
  std::shared_ptr<const struct TownLine>
      line;              // where it is painted, see town_lines.h
  std::string arrows[2]; // on the asphalt where it ends, for those who arrive
                         // there that way: a letter for each lane from the
                         // left, L T R or B for buses
  struct Mark {
    float s;    // metres from its start
    int d;      // for those who drive that way, 2: for either
    bool inner; // beside a median: in the first of his lanes, not between the
                // two directions
  };
  std::vector<Mark> marks; // single ones to turn left, on the way
  bool bridge() const;
  bool tunnel() const;
  // Lanes from the middle outwards: width of one, and how far out lane i lies.
  // As in offsets() of tools/city_roads.py.
  float laneW(int n) const;
  // With more lanes one way than the other the line between them lies off the
  // middle of the asphalt: so far to the right of those who drive that way. The
  // same for all lanes of a road one way beside a bicycle lane.
  float skew(bool against) const;
  float lane(int i, int n) const;
  bool town() const;         // in a built-up area
  bool core() const;         // down town
  bool plain() const;        // too quiet for a yellow line
  bool ring() const;         // roundabout
  bool halt(bool end) const; // a stop sign on the approach, never for traffic
                             // already circulating
  bool high() const;
};
// What is known about how something looks: lines "key=value" from the city's
// file. Keys are listed in kit_landmarks.inc.
struct TownLook {
  std::vector<std::pair<std::string, std::string>> kv;
  vec4 sign{0, 0, 0, 0}; // its lettering in the atlas, painted at start-up
  explicit TownLook(const std::string &s = "");

  const char *get(const char *k, const char *usual = "") const;

  bool has(const char *k) const;
  bool is(const char *k, const char *v) const;
  float num(const char *k, float usual) const;
  unsigned ink(const char *k, unsigned usual) const;
  std::vector<float> nums(const char *k) const;
};
struct TownThing { // stands free: a memorial, the trusses of a bridge
  int look;
  vec2 p;
  float yaw, len, hw;
};
enum TownAge {
  TA_SUBURB,
  TA_OLD,
  TA_NEW,
  TA_POSTWAR
}; // about 1970 to 1999, before 1945, since 2000, 1945 to 1970
struct TownHouse {
  int kind, floors, seed, main, name, look;
  uint32_t front;
  float H, y0; // top and foot above the pavement
  float base;  // of the ground it was built on, one height for all of it
  int era;     // TownAge, of anything not a house: that of the houses round it
  bool old() const;
  std::vector<vec2> p;
  std::vector<std::vector<uint8_t>> part;
  struct Shop {
    int name, wall; // wall: from this corner to the next
    float x;    // where along it, 0..1 from its left as seen from the street
    char trade; // see kit_city.inc; a capital: branch of a chain
    char sells = 0;        // see shopping.h, 0 nothing
    int week = -1;         // its opening hours in Town::weeks, -1: nobody knows
    int nth = -1;          // its place in the list of the tile
    int bay = 0, bays = 0; // its place among the bays of the wall, x is the
                           // middle of it; bays 0: a wall that is not divided
    float share = 0; // of the wall, where bays are not alike: a described front
                     // and its guests
    float part() const;
  };
  std::vector<Shop> shop; // in order along each wall
  // What tools/city_houses.py knows of a house, for kit_styles.inc. In metres
  // from the left end of its front wall as seen from the street: x along it, z
  // out of it.
  struct Box {
    float x0, x1, z0, z1, eave, rise;
    int form; // 0 ridge along the front, 1 gable to the street, 2 hipped, 3
              // flat
  };
  struct Plan {
    int style = 0,
        year =
            0; // style: from 1 on, 0: nothing is known, as in packs without it
    int gate = 255, door = 255;   // walls of garage and front door
    float gx = 0, gw = 0, dx = 0; // left end and width of the garage door,
                                  // middle of the front door, along their walls
    float driveX = 0, driveZ = 0, driveHalf = 0;
    std::vector<Box> box; // the main one first
  } plan;
  // Height of a wall above the pavement, f of its length from its left as seen
  // from outside: a storey less where a lower part of the house stands behind
  // it.
  float top(int wall, float f = .5f) const;

  float low() const;
};
struct TownStalls { // a row on a parking lot: from its corner p at the aisle
                    // along u, n places reaching along v
  static constexpr float W = 2.8f, D = 5.5f;
  vec2 p, u, v;
  int n;
  bool blue;   // starts with places for the disabled
  bool yellow; // its lines
};
struct TownLayer {
  TownClass k;
  std::vector<vec2> v;
  std::vector<uint32_t> i;
  std::vector<uint8_t> up; // height of each corner above the road, 255 a kerb
  bool stone = false;      // TC_HARD: gravel
  std::vector<int16_t>
      dip; // cm below grade on banks, depth of the bed on water
};
struct TownTile {
  float x0, z0;
  std::vector<TownLayer> layer;
  std::vector<vec4>
      edge[5]; // kerbs, upright shores, sides of decks over water, banks under
               // decks, head walls of culverts with the pipe to their left:
               // from (x, y) to (z, w)
  std::vector<vec2>
      brim; // of each upright shore how far below the land it ends, at both
            // ends; -.01: a wall the city built, -.02: with a rail
  std::vector<TownHouse> house;
  struct Tree {
    vec2 p;
    uint8_t kind, size; // kind: 0 to 4 leafy, 5 a high spruce, 6 a young one, 7
                        // a cedar. size: 150 in a street down town
    bool green() const;
  };
  std::vector<Tree> tree;
  struct Fence {
    vec2 a, b;
    uint8_t kind;
  };
  std::vector<Fence> fence;
  // From the city's own maps. known: it has drawn this piece of town, so
  // nothing is to be made up here.
  enum {
    FX_LAMP,
    FX_POSTTOP,
    FX_HYDRANT,
    FX_POLE,
    FX_POLELAMP,
    FX_STOP,
    FX_YIELD,
    FX_MAIL,
    FX_RACK,
    FX_BENCH,
    FX_TRASH,
    FX_PHONE,
    FX_LAMP2,
    FX_BOARD,
    FX_BOARD2,
    FX_LOTLIGHT,
    FX_N,
    FX_SIGN = 16,
    FX_SIGN_END = 31
  }; // from FX_SIGN on: faces of Kit::SignFace, out of tools/city_signs.py
  struct Fixed {
    vec2 p;
    float yaw;
    uint8_t kind;
  };
  struct Wall {
    int kind;
    std::vector<vec2> p;
  };
  enum { FX_BOX = 32, FX_TRANSFORMER = 33 }; // after signs
  bool known = false, hydro = false;
  std::vector<Fixed> fixed;
  std::vector<vec4> wire; // from pole (x, y) to pole (z, w)
  std::vector<vec4>
      movedPole; // old and new foot, so the span in the next tile follows it
  std::vector<Wall> wall;
  std::vector<uint32_t>
      bin[32 * 32]; // triangles by 8 m cell: layer << 24 | first index / 3
  bool clearOfHouses(vec2 q, float room) const;

  // Outlines were rounded one by one, so hairlines lie between neighbours.
  // Whoever stands in one stands on what is next to it: taken for road, a seam
  // in the pavement is a kerb down and up again, and a board rolling along it
  // rattles without end.
  struct Shore { // metres below the land, on dry ground; metres of water, also
                 // under a deck. And how both change
    float dip = 0, bed = 0;
    vec2 slope{0, 0}, fall{0, 0};
  };
  TownClass at(float x, float z, float *up = nullptr, vec3 *n = nullptr,
               bool *wet = nullptr, Shore *sh = nullptr) const;

  int hit(float x, float z, float *up = nullptr, vec3 *n = nullptr,
          bool *wet = nullptr, Shore *sh = nullptr) const;
};

#include "highway.h"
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
  struct Node {
    vec3 p;
    bool signal;
    bool lines = false; // its crossings are two lines, no ladder
    bool calm = false;  // a light for people on foot: the road has green three
                        // quarters of the time
    vec2 group;
    float cut = 0;
    std::vector<vec3> bulb;
  };
  std::vector<Node> node;
  std::vector<TownRoad> road;
  struct Path {
    int kind; // 0 bicycle, 1 walking, 2 trail
    std::string name;
    std::vector<vec2> p;
  };
  std::vector<Path> paths;
  struct Ramp {
    vec2 a, b;
    int flags;    // 1 paint, 2 studs, 4 twin lines
    int ride = 0; // computed at load: side of the ladder for bicycles
  };
  std::vector<std::vector<Ramp>> ramps;
  const std::vector<Ramp> &rampsAt(float x, float z) const;
  bool onCrossing(vec2 p, float beyond, bool marked) const;

  struct Place {
    int kind, name;
    vec2 p;
  };
  struct BusLine {
    int name; // what the bus has over its windshield
    std::vector<Place> stop;
  };
  std::vector<BusLine> line;
  TownSides sides;
  std::vector<Place> district,
      poi; // poi kinds: 1 fuel 2 hospital 3 police 4 school 5 fire station 6
           // skate park 7 bus stop 8 with a shelter 9 with none 10 plane 11
           // helicopter 12 church 13 food for the poor
  struct Track {
    bool bridge;
    float room; // free height below a bridge
    int look;
    std::vector<vec3> p; // y: above the ground, as of a road
    vec2 lo, hi;
    bool low() const;
    vec3 mid() const;
  };
  std::vector<Track> rail;
  std::vector<TownLook> looks;
  std::map<int, TownLook>
      fronts; // by the name of the shop: what the real front over it looks
              // like, see kit_fronts.inc
  std::vector<TownLook>
      styles; // common looks of shop fronts, see kit_ground.inc
  std::vector<TownLook> homely; // kinds of houses, see kit_styles.inc
  std::vector<TownThing> thing;
  std::vector<TownThing> banners; // runs of decorated lamp posts
  struct Patio {
    vec2 p, out;
    float depth, width;
  };
  std::vector<Patio>
      patios; // ground floor only, where they replace surveyed fences
  std::vector<std::pair<int, int>>
      barred; // turns that are not allowed, sorted: from which half of a road
              // to which (road * 2 + direction), see tools/city_turns.py
  bool bars(int from, int to) const;
  std::vector<Week> weeks; // opening hours, see hours.h
  struct Tower {
    float h, y0;
    int seed, look;
    vec2 p[4];
  };
  std::vector<Tower> tower;
  std::vector<TownStalls> stalls;
  std::vector<uint8_t> over; // class of every 8 m square
  static constexpr float G =
      16; // spacing of the two grids, in centimetres: the ground, and how far
          // below it any water lies
  std::vector<int16_t> hill, deep;
  int gx = 0;
  std::vector<std::vector<int>> roadsIn; // by tile

  struct In {
    const uint8_t *p, *e;
    template <class V> V g() {
      V v{};
      if (p + sizeof v <= e)
        memcpy(&v, p, sizeof v);
      p += sizeof v;
      return v;
    }
    std::string s(size_t n);

    std::string s();
    // n numbers of so many bytes, each as the step from the one before; all
    // their low bytes come first. See steps() in tools/city_bake.py
    template <class F>
    void steps(size_t n, int bytes, F &&put, bool sum = true) {
      if (p <= e && n * bytes <= size_t(e - p))
        for (size_t i = 0, v = 0; i < n; i++) {
          uint32_t d = 0;
          for (int b = 0; b < bytes; b++)
            d |= (uint32_t)p[i + n * b] << 8 * b;
          v = sum ? (uint32_t)(v + d) : d;
          put(i, (uint32_t)v);
        }
      p += n * bytes;
    }
    std::string text(); // colours, words, fronts: may pass 64 KB
  };
  static std::vector<uint8_t> inflate_(const uint8_t *z, size_t n, size_t raw);

  std::vector<uint8_t> all; // file as it is
  size_t dir = 0;
  mutable std::vector<std::atomic<TownTile *>> tile;
  mutable std::mutex lock[16];

  // Name shown in the menu without loading everything.
  static std::string title(const std::string &path);

  static std::string folder();

  static std::vector<std::string> list();

  bool load(const std::string &nm);

  // Bicycle lanes from "bikes=road way kind s0 s1 off w;". way 1: left of the
  // road. kind 4 lies behind the kerb and is no part of the road; 8 more:
  // green.
  void cycle();

  void level(); // see water.h
  void paint(); // see town_lines.h
  // ---- past the last tile, see edge.h ----
  struct Way { // a road that leads out of the city, drawn on from where the
               // pack ends
    std::vector<vec2> p,
        back; // back: from the same place into the city, some 300 m
    float hw;
    int rank;
    int yellow; // where its yellow line is: 0 in the middle, -1 on the left as
                // he drives out, 1 on the right
    vec2 lo, hi;
  };
  std::vector<Way> ways;
  std::vector<float> rim; // height of the border, smoothed, once round
  bool past(float x, float z) const;
  float outside(float x, float z) const;

  float outside(vec3 p) const;
  void fringe();
  float knoll(int a, int b) const;
  float beyond(float x, float z, vec2 *slope) const;
  float verge(float x, float z, bool *road) const;
  // ---- the lie of the land ----
  // Straight between the corners of the grid, on triangles cut from the north
  // west corner of each square to the south east one. What is drawn is cut
  // along the same lines (drape() in kit_town.inc), so that nobody stands above
  // or below what he sees. Everything a tile is built from is measured from
  // here up.
  float grid(const std::vector<int16_t> &g, float x, float z,
             vec2 *slope = nullptr) const;

  float land(float x, float z,
             vec2 *slope = nullptr) const; // as if no street were dug into it
  Oval oval;                               // the speedway, see speedway.h
  std::vector<Underpass> cuts;
  std::vector<uint8_t> dug; // by square of the grid: which of them, from 1
  const Underpass *cutAt(float x, float z) const;

  std::vector<uint8_t>
      shelf; // by cell of the overview: the ground slopes down to water there
  float dip(float x, float z, vec2 *slope = nullptr) const;

  float sunk(float x, float z, vec2 *slope = nullptr) const;

  const Underpass *bore(float x, float z, float *along = nullptr) const;

  bool lidded(float x, float z) const;

  float lift(float x, float z, vec2 *slope = nullptr) const;

  float plain(float x, float z, vec2 *slope = nullptr) const;

  vec3 onLand(vec3 p) const;
  float lift(vec3 p) const;
  float waterAt(float x, float z) const;
  // Of the crossings at its ends none is there: a short piece inside of one
  // wide crossing, or a right turn behind an island. L: metres of road. Paint
  // and people go by this.
  bool uncrossed(const TownRoad &r, float L) const;

  vec3 up(vec3 p, bool atop = false)
      const; // a raised road does not follow a bank below it. atop: of a road
             // that goes over a cut, its heights are above the land
  // Normal as light should see it: no creases.
  vec3 shine(float x, float z) const;

  static vec3 normal(vec2 slope);
  // A line over the ground, with a point wherever it would else leave it by
  // more than a few centimetres.
  std::vector<vec3> draped(const std::vector<vec3> &p, bool atop = false) const;

  int ix(float x) const;
  int iz(float z) const;
  const char *text(int i) const;
  // Shops of a wall get a bay each, as near where they are mapped as the others
  // let them, those with a known front before the rest. Done once: walls, doors
  // and the map go by the same x.
  void settle(TownHouse &h) const;

  const TownLook *front(int nm) const;

  bool central(vec2 p) const;

  const TownLook *style(const char *name) const;

  // One of them for a shop nobody has described: made for such a building (row
  // plaza box big office), as often as it is seen in such a part of town. None
  // while "looks_everywhere" is off.
  const TownLook *style(const char *kind, vec2 p, uint32_t seed) const;

  // Local colour from the pack's "look": what is printed on police cars, shirts
  // and so on; or, where it says nothing, the usual.
  std::string say(const char *key, const char *usual) const;

  // Colours of a kind of wall here ("palette" in the city's file), else the
  // usual ones. One is taken by n.
  unsigned shade(const char *key, int n,
                 std::initializer_list<unsigned> usual) const;

  unsigned ink(const char *key, unsigned usual) const;

  TownClass rough(float x, float z) const;

  // At the start the whole city is asked about its ground: 600 MB if every tile
  // stayed. While one of these lives, this thread keeps only the last tiles
  // nobody had. A tile is good until the next is asked for.
  struct Glance {
    std::map<size_t, std::unique_ptr<TownTile>> own;
    Glance *was = now();
    Glance() { now() = this; }
    ~Glance() { now() = was; }
    Glance(const Glance &) = delete;
    Glance &operator=(const Glance &) = delete;
    static Glance *&now();
  };
  // A tile is unpacked when first asked for and stays: all of London is 1.4 GB.
  // Any thread.
  const TownTile &get(int a, int b) const;

  TownTile *parse(int a, int b) const;

  // The surveyed poles can predate a corner rebuild. Once the actual kerbs
  // are known, move obstructions to the nearest clear patch beside the ramp.
  // During parse only this tile is available, even if a wire crosses its edge.
  void clearCrossings(TownTile &t) const;

  vec2 wireEnd(vec2 p) const;

  TownClass at(float x, float z) const;

  // Of the dry land, or the bed where there is water. y: whoever asks from
  // below a deck is told of the bed under it.
  float height(float x, float z, float y = 1e9f, TownClass *what = nullptr,
               vec3 *n = nullptr) const;

  float lotRise(vec2 p) const;

  bool wet(float x, float z) const;

  static bool
  low(TownClass k); // base level before the heights of individual corners
  // Is the police station at or near a place the second force's? Told by its
  // name.
  bool secondForce(vec2 q, float r, bool usual) const;

  int districtOf(float x, float z) const;
};
extern Town gTown;
std::string farText(float m);
// Where a new game starts, and where the player goes when there is nowhere
// else.
vec3 startAt();
// Which city: the one named on the command line or in GRIDLOCK_CITY, else the
// last one played, else London, else any there is. "new-york" is the built-in
// one the program began with, kept for later work: only by name, or when there
// is no pack at all.
extern char **gArgv;
std::string cityNote();

void chooseCity(int argc, char **argv);

void goToCity(const std::string &file);
