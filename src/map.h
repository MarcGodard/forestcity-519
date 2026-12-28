#pragma once
// ============================================================================
//  4. THE MAP
//     Midtown on its real grid: 34th to 60th Street, 12th Avenue to 1st, with
//     Broadway cutting across it, the Hudson, the bridge and the Palisades.
//     x runs east, z runs south, y up, metres. 47th Street is z = 0. This file
//     holds the numbers everything else agrees on: where roads, lanes, signals,
//     blocks, land and water are. No geometry is made here.
// ============================================================================

static const int AV_N = 14, ST_LO = 33, ST_HI = 60;  // avenues 12..1 (index 0..13), streets by their number
static const float AV_P = 176, ST_P = 76, AV_X0 = -440, WALK_AV = 5, WALK_ST = 5.5f;
static const float WATER_Y = -2.2f, SHORE_W = -478, SHORE_E = 1908, NJ_SHORE = -1270, NJ_TOP = -1375, NJ_Y = 40, NJ_LOW = 2, RIVERBED = -9;
extern  float MAP_X0 , MAP_X1 , MAP_Z0 , MAP_Z1 ;  // the player is turned back here
enum Av { A12, A11, A10, A9, A8, A7, A6, A5, AMAD, APARK, ALEX, A3, A2, A1 };
extern  const char *AV_NAME[AV_N] ;

float avX(int i);                            // centre line of an avenue
float stZ(int n);                             // centre line of a street
float avHW(int i);  // half width of the roadway, kerb to centre
float stHW(int n);
int avDir(int i);

                                                                                                        // 1 uptown (-z), -1 downtown (+z), 0 both
int stDir(int n);  // 1 eastbound (+x), -1 westbound, 0 both

// Broadway: a straight cut from Columbus Circle to Herald Square, one way downtown.
extern  const vec2 BWAY_A, BWAY_B;
static const float BWAY_HW = 7, BWAY_WALK = 4.5f;
float bwayX(float z);
extern  const vec2 BWAY_D ;  // heading downtown

// Central Park (its southern end) and its pond.
static const float PARK_X0 = 277, PARK_X1 = 779, PARK_Z0 = -1420, PARK_Z1 = -926;
extern  const vec2 POND;
static const float POND_R = 46, POND_Y = -.35f;
bool inPark(float x, float z);
bool inRiver(float x, float z);

// The bridge: up the 57th Street corridor from 10th Avenue, over 11th and 12th, across the Hudson onto the cliff top.
static const float BR_Z = -760, BR_HW = 10, BR_OUT = 12.8f, BR_X0 = -98, BR_X1 = -470, BR_X2 = NJ_TOP, BR_Y1 = 28, BR_YM = 43, BR_TOWER_E = -590,
                   BR_TOWER_W = -1150, BR_TOWER_H = 118;
float bridgeY(float x);











// Would something h metres high standing at p poke into the viaduct above it?
bool underDeck(vec3 p, float h);



// Where the roads of the interchange beside the eastern tower lie: a two-way ramp up from 12th Avenue at 52nd Street, which splits into the way off the bridge
// and the way onto it (under the deck, round a loop and in from the north).
extern  const vec3 RAMP_FOOT, RAMP_FORK, BR_JOIN;
static const float RAMP_HW = 5.4f, SPUR_HW = 3.9f, TOLL_HW = 18, TOLL_X = -1490;
// Points every step metres along straight runs and arcs; pitch(s) gives the slope at each distance, and heights are scaled so the path ends at y1.
struct Tracer {
  std::vector<vec3> p;
  vec2 at;
  float dir;  // dir: heading, 0 = +x, turning right increases it
  Tracer(vec2 o, float d) : at(o), dir(d) { p.push_back({o.x, 0, o.y}); }
  Tracer &run(float L, float step = 4);







  Tracer &turn(float ang, float r, float step = 3);










  std::vector<vec3> climb(float y0, float y1, const std::function<float(vec3, float)> &pitch);










};
// The road down the face of the Palisades: out of Pershing Road, a long leg north, two hairpins, and into River Road.
const std::vector<vec3> &cliffRoad();











const std::vector<vec3> &rampUp();







std::vector<vec3> bend(vec2 a, vec2 ta, vec2 tb, vec2 b);







  // a smooth curve between two headings
// Gives a ramp its heights: it lies on the deck while within the bridge's width, and climbs evenly from there to height y, which it keeps for the last `level`
// metres.
std::vector<vec3> hang(std::vector<vec3> v, float y, float level);


















const std::vector<vec3> &rampOff();


                                           // deck to fork: leaves the eastbound side
const std::vector<vec3> &rampOn();


















extern  const float NJ_AV[3] ;
extern  const char *NJ_AV_NAME[3] ;
extern  const float NJ_ST[10] ;
static const float NJ_HW = 6.5f, RIVER_RD = -1300;
static const float YARD_X = -1150, YARD_Z0 = 470, YARD_Z1 = 700, PIT_X0 = -1812, PIT_X1 = -1580, PIT_Z0 = 452, PIT_Z1 = 760, PIT_Y = 26, EDR_X = 1895,
                   EDR_HW = 7.4f;               // the export terminal's landfill; the quarry; the drive along the East River
extern  const vec3 NJ_YARD;  // stolen cars are delivered here
bool onFill(float x, float z);
bool inPit(float x, float z);

float landNoise(float x, float z);











// The brink of the cliff: x of the edge of the plateau. Straight where the bridge lands and where the road runs below.
float brink(float z);




float talusTop(float z);  // where the bare columns end and the fallen rock begins

// The motocross course on the quarry floor: a closed line with the height of the dirt above the floor at every half metre.
struct Course {
  std::vector<vec3> p;
  std::vector<vec2> gate;
  float len = 0;
};
const Course &njCourse();
















































extern  const std::vector<vec3> NJ_TRACK ;  // gates of the motocross course, in order, start line first; it is a closed lap
// Jersey land that is not simply flat, on two grids: the cliff strip every 2 m and the quarry every metre. Meshes use the same points and diagonals, so wheels
// meet what the eye sees.
struct NjLand {
  static constexpr float CX0 = -1386, CZ0 = -1500;
  static const int CX = 41, CZ = 1351, PX = 233, PZ = 309;
  std::vector<float> cliff, pit, rut;  // rut: distance from the middle of the dirt track
  static float tri(const std::vector<float> &g, int nx, int nz, float u, float v);






  float cliffY(float x, float z) const;
  float pitY(float x, float z) const;
  static float talus(float x, float z);







  NjLand() {
    const auto &r = cliffRoad();
    size_t n = r.size(), h1 = 0, h2 = 0;
    for (size_t i = 0; i < n; i++) {
      if (r[i].x < -1340 && r[i].z < r[h1].z) h1 = i;
      if (r[i].x > -1343 && r[i].x < -1317 && r[i].z > r[h2].z - (r[h2].x < -1343 ? 1e4f : 0)) h2 = i;
    }
    const float S0 = NJ_HW + 1.7f;  // the level shelf the road needs
    cliff.resize(CX * CZ);
    for (int j = 0; j < CZ; j++)
      for (int i = 0; i < CX; i++) {
        float x = CX0 + i * 2, z = CZ0 + j * 2, y = talus(x, z);
        if (z > -80 && z < 230 && x > brink(z)) {
          float W = 1 / 36.f, H = y * W;
          size_t cut[4] = {0, h1, h2, n - 1};
          for (int k = 0; k < 3; k++) {
            float bd = 1e9f, by = 0;
            for (size_t q = cut[k]; q < cut[k + 1]; q++) {
              vec3 a = r[q], e = r[q + 1] - a;
              float L2 = e.x * e.x + e.z * e.z;
              if (L2 < 1e-6f) continue;
              float t = sat(((x - a.x) * e.x + (z - a.z) * e.z) / L2), dx = x - a.x - e.x * t, dz = z - a.z - e.z * t, d = dx * dx + dz * dz;
              if (d < bd) {
                bd = d;
                by = a.y + e.y * t;
              }
            }
            float d = std::max(0.f, sqrtf(bd) - S0), w = sat(1.4f - d / 40) / (d * d + .0004f);
            W += w;
            H += w * by;
          }
          y = H / W;
        }
        if (x > -1308) y = NJ_LOW;
        cliff[j * CX + i] = y;
      }
    pit.resize(PX * PZ);
    rut.resize(PX * PZ);
    std::vector<float> bd(PX * PZ, 1e9f), by(PX * PZ, 0);
    const auto &c = njCourse();
    for (auto &q : c.p) {
      int a = (int)(q.x - PIT_X0), b = (int)(q.z - PIT_Z0);
      for (int j = std::max(0, b - 9); j <= std::min(PZ - 1, b + 10); j++)
        for (int i = std::max(0, a - 9); i <= std::min(PX - 1, a + 10); i++) {
          float dx = PIT_X0 + i - q.x, dz = PIT_Z0 + j - q.z, d = dx * dx + dz * dz;
          if (d < bd[j * PX + i]) {
            bd[j * PX + i] = d;
            by[j * PX + i] = q.y;
          }
        }
    }
    for (int j = 0; j < PZ; j++)
      for (int i = 0; i < PX; i++) {
        float x = PIT_X0 + i, z = PIT_Z0 + j, w = 5 * landNoise(x * .05f, z * .05f),
              e = std::min(std::min(x - PIT_X0, PIT_X1 - x), std::min(z - PIT_Z0, PIT_Z1 - z)) - w;
        auto face = [](float a) { return smooth(0, 2.2f, a); };  // two benches cut into the rock, then the floor
        float d0 = sqrtf(bd[j * PX + i]);
        rut[j * PX + i] = d0;
        float y = NJ_Y - 7 * face(e - 3) - 7 * face(e - 14);
        float rx = x - (PIT_X0 + 12);
        if (fabsf(rx) < 9 && z < PIT_Z0 + 106)
          y = lerp(NJ_Y - 14 * smooth(4, 104, z - PIT_Z0), y, smooth(6, 9, fabsf(rx)));  // the haul road down from the north
        if (e > 17) y += .8f * (landNoise(x * .09f, z * .09f) - .5f) * sat((e - 17) / 6);
        float d = d0;
        if (d < 9) {
          float t = PIT_Y + .1f + by[j * PX + i];
          y = lerp(t, y, smooth(4.6f, 8.6f, d));
        }
        pit[j * PX + i] = y;
      }
    for (size_t k = 0; k + 12 < c.p.size(); k += 2) {  // banked walls on the outside of the bends
      vec3 a = c.p[k + 6] - c.p[k], b = c.p[k + 12] - c.p[k + 6];
      float t = cross(flat(a), flat(b)).y;
      if (fabsf(t) < .5f) continue;
      vec3 q = c.p[k + 6], o = norm(vec3{-a.z, 0, a.x}) * (t > 0 ? 1.f : -1.f);
      for (float s = 2; s < 8.5f; s += .5f)
        for (float f = -1; f <= 1; f += .5f) {
          vec3 g = q + o * s + norm(flat(a)) * f;
          int i = (int)roundf(g.x - PIT_X0), j = (int)roundf(g.z - PIT_Z0);
          if (i < 0 || j < 0 || i >= PX || j >= PZ) continue;
          float h = PIT_Y + .1f + q.y + 2.3f * powf(sat((s - 1.6f) / 4.4f), 1.7f) * smooth(8.5f, 7, s);
          pit[j * PX + i] = std::max(pit[j * PX + i], h);
        }
    }
  }
};
const NjLand &njLand();



float njY(float x, float z);






float parkHill(float x, float z);






// Height of the land itself (no kerbs, decks or buildings).
float terrainY(float x, float z, float y = 1e9f);




bool terrainFlat(float x, float z);
vec3 terrainN(float x, float z);









// How far the ground falls or climbs from a to b: a kerb is what comes on top of it.
float slopeTo(vec3 a, vec3 b);
float waterY(float x, float z);


  // surface height, or far below when there is none

// ---- blocks ----------------------------------------------------------------
// Block (i, n) lies between avenues i and i+1 and between street n+1 (north) and street n (south).
enum Special {
  BK_CITY,
  BK_SKATE,
  BK_TIMES,
  BK_EMPIRE,
  BK_HERALD,
  BK_GARDEN,
  BK_POST,
  BK_BRYANT,
  BK_ROCK,
  BK_MOMA,
  BK_PATRICK,
  BK_CENTRAL,
  BK_CHRYSLER,
  BK_CITICORP,
  BK_PLAZA,
  BK_CARNEGIE,
  BK_PORTAUTH,
  BK_JAVITS,
  BK_LEVER,
  BK_CIRCLE,
  BK_PARK,
  BK_HELMSLEY
};
enum District { DS_HELLS, DS_THEATER, DS_GARMENT, DS_MIDTOWN, DS_EAST, DS_TURTLE, DS_UPPER, DS_PIERS, DS_PARK, DS_JERSEY, DS_BRIDGE, DS_RIVER };
extern  const char *DS_NAME[12] ;
typedef std::vector<vec2> Poly;  // convex, counter-clockwise seen from above with x right and z down the page (interior on the left of each edge in x,-z)
struct Block {
  int id, i, n;
  float x0, x1, z0, z1;
  std::vector<Poly> pad;
  int special;
};  // x0..z1: kerb rectangle. pad: its kerb outline, split in two where Broadway passes

float polyArea(const Poly &p);







Poly clipPoly(const Poly &p, vec2 o, vec2 n);









// Moves every edge inwards by its own distance d(edge outward normal).
Poly insetPoly(const Poly &p, const std::function<float(vec2)> &d);









int specialAt(int i, int n);























enum { DS_TOWN = 100 };  // district i of a city pack is DS_TOWN + i
const char *districtName(int d);
int districtAt(vec3 p);














// ---- roads, lanes and signals ----------------------------------------------
enum RoadKind { RK_AVENUE, RK_STREET, RK_BROADWAY, RK_BRIDGE, RK_JERSEY };
struct Road {
  const char *name;
  RoadKind kind;
  std::vector<vec3> p;
  float hw;
  std::vector<float> fwd, back;
  float spd;
  int n0, n1;
};  // one stretch between two junctions. fwd/back: lane offsets from the centre line, measured to the right of each lane's own heading, inner lane first
struct Lane {
  std::vector<vec3> p;
  std::vector<float> d;
  float len = 0, spd = 12;
  int road = -1, idx = 0, n0 = -1, n1 = -1, phase = 0, left = -1, right = -1, turn = 0;
  bool link = false, bay = false, arrow = false;  // arrow: goes left on an arrow of its own only, see Traffic::arrows()
  bool against = false;  // runs against the points of its road
  std::vector<int> next;
  std::vector<int> bus;  // paths only the buses of a line take: nobody else knows of them, see busLinks()
};  // link: a path across a junction. turn: -1 left, 0 straight, 1 right, 2 U. bay: the one in the middle of a town road, only to turn left from; `right` of it lies the inner lane, which knows nothing of it
struct Junction {
  vec3 p;
  float rx = 8, rz = 6, off = 0;
  bool signal = false, calm = false;  // calm: one that only people on foot call, see Town::Node
  float green[2] = {22, 14}, arrow[2] = {0, 0}, yellow = 3, clear = 1;  // seconds. arrow: to turn left, before the green of that phase, 0 without. In a town by the size of the crossing, see buildTown()
  vec3 heads[2] = {};  // which way those go who have the arrow
  std::vector<int> in, out;
};
enum Signal { SG_GREEN, SG_YELLOW, SG_RED };

struct RoadMap {
  std::vector<Junction> node;
  std::vector<uint8_t> armPhase;  // a town: road * 2 + end, which green that arm has, also where cars only leave
  std::vector<Road> road;
  std::vector<Lane> lane;
  std::vector<Block> block;
  int grid[AV_N][ST_HI + 1], join = -1;  // join: where the ramps meet the bridge
  std::vector<int> bayOf;  // by town road * 2 + direction: its lane in the middle, or -1
  std::vector<uint8_t> open, over, past;  // see bays()
  std::vector<std::vector<int>> bin;
  static constexpr float BIN = 48;
  int BX = 82, BZ = 54;  // lanes hashed by where they pass

  static void seal(Lane &l);




  vec3 at(int id, float s, vec3 *dir = nullptr) const;









  int binOf(float x, float z) const;



  // Nearest lane to a point; dir (optional) prefers lanes heading that way. Links are skipped unless asked for.
  int nearest(vec3 p, float *s = nullptr, vec3 dir = {0, 0, 0}, bool links = false, float maxD = 30) const;




























  // Lanes passing within r of a point.
  void around(vec3 p, float r, std::vector<int> &out, bool links = false) const;
















  // ---- signals: in New York a 44 s cycle, avenues first, set off along each avenue the way it runs, so a platoon can ride the greens ----
  static constexpr float CYCLE = 44;
  Signal light(int nd, int phase, float t) const;


















  Signal lamp(const Lane &l, float t) const;  // what somebody on this lane sees
  // A light between two junctions, for people on foot alone: they cross right at the node, and one of the two roads that meet there has it all to itself. Else -1.
  int crossed(int nd) const;
  // May people cross in front of traffic of this phase, and will they make it? (the other phase has the green)
  bool walk(int nd, int phase, float t, float need = 7) const;



  int addNode(vec3 p, float rx, float rz, bool sig);









  // Lays a stretch of road between two junctions and its lanes, trimmed back to the stop lines.
  void addRoad(const char *name, RoadKind k, std::vector<vec3> p, float hw, std::vector<float> fwd, std::vector<float> back, float spd, int a, int b, const TownLine *lead = nullptr, const uint8_t *bay = nullptr);















































































































  // Half g of a road is a few metres between two lights, and whoever comes into it out of h can only go back from there.
  std::vector<std::vector<int>> starts;  // by junction: the halves of roads that begin there
  static vec3 heads(int h, bool end);




  bool home(int h, int g) const;







  // Which roads of the pack get a lane of their own in the middle, by road * 2 + direction: 1 out of the inner lane, 2 it goes on from the road before. None where it would lead nowhere.
  // over: he turns left only past the first half of a divided road, so the lane leads into the inner one of the short piece between the halves, and the others move over by one.
  // past: the same without a lane in the middle, where two divided roads cross: his lanes to turn left from go on as such over the first half.
  void bays();



























































  // Fastest way by car from a to b as points along the lanes, ends included. A few milliseconds: ask when the goal changes or every second or so, not every
  // tick. Empty when there is none.
  struct Leg {
    size_t at;  // the first of its points
    int lane;
  };
  std::vector<vec3> route(vec3 a, vec3 b, vec3 heading = {0, 0, 0}, std::vector<Leg> *legs = nullptr) const;




















































































  void link(int a, int b, int nd, int turn);














































































  // How far to the right of the middle of its road a lane runs s metres from its start, as he drives: in a city pack it shifts near the ends, see TownLine.
  float aside(int id, float s) const;
















  int laneOf(int l) const;





  void connect();





































































































  // Where two divided roads cross, those who turn left from either side drive past each other in the middle. The halves of a road often lie closer together there than
  // their lanes are wide, and they would meet head on: both move over to the right.
  void pass();






















  // Who turns left over a divided road drives past the middle of it and then into a lane that begins beside him or even behind him: one even curve over the path to the middle, the piece
  // there and the path out of it, or he makes a hook at a walk while everybody waits.
  std::vector<std::array<int, 3>> swept;  // the paths it has changed: to the middle, the piece there, out of it
  void sweep();





































































































  // Two lanes that go over a crossing side by side keep the room between them that they have before and behind it: where it would shrink, the right one is led by the left one.
  void abreast();



































  void hash();












  // The same graph out of a city pack. Heads for no compass: phases are told by the angle to the junction's first road.
  void buildTown();




























































































































  // Where a bus goes over a crossing from one street into another and no lane of the pack leads there: a path of its own.
  void busLinks();

























  void build();























































































































































  const Block *blockAt(float x, float z) const;





  // Street name under a point, for the HUD.
  const char *nameAt(vec3 p) const;



};
extern  RoadMap gMap;
// Two divided roads cross at four nodes a few metres apart, each with its lights. Whoever is between them has passed the light already and clears the crossing.
bool inBox(const Lane &l);
// Bus stops of a city pack, each at the kerb of the road it belongs to. n: towards that road, d: the way the bus stands.
struct TownStop {
  vec3 p, n, d;
  int road;
  bool shelter;
  float wait = 1.5f;  // from the kerb to the queue
  void queue(const TownRoad &r, int side, float s);


  int id = 0;  // its place in townStops()
  int of = -1;  // the stop of the timetable; its road is -1 on a plaza or campus, where the pack has only asphalt
};
// Where the bus of a way stops m metres from its start: the edge of the street it is on there, clear of the corners, or beside its line on a plaza.
TownStop poleFor(const Transit::Way &w, float m);






























// The poles of the timetable, one for all ways that stop within 22 m, the commonest way first; most stops have one.
std::vector<TownStop> poles();























const std::vector<TownStop> &townStops();








































const TownStop *stopOf(int of, vec3 near = {0, 0, 0});












const TownStop *poleOf(const Transit::Way &w, int k);  // of this way there
// For placing somebody beside a road. Try the next few steps if a drive cuts the walk.
bool walkBeside(const TownRoad &r, vec3 p, int side, vec3 &out, float *yaw = nullptr);


























// City packs: the pavement nearest to a place, or the grass where there is none. yaw: looking away from the road.
vec3 pavement(vec3 p, float *yaw = nullptr);








































// ---- printing for vehicles ---------------------------------------------------
// Plates, liveries, badges, dials and cracked glass, painted once into the shared atlas before the meshes are built.
struct CarSigns {
  static const int PLATES = 16;
   static unsigned stripe[2] ;
  // Printing for the second force of a city pack (highways and out of town) takes the place of the first while its cars are built.
  static void other();






   static vec4 plate[PLATES], cabDoor, cabRoof[2], cabMedal, cabAd[3], copDoor, copRear, copRoof, hwDoor, hwRear, hwRoof, lawSign[2], truck[4], truckRear, van[4], medic, learner, haul[2], busAd[4], busDest[3],
      busNum, busName, busNo[4], busNoW[4], busRoute[3], busSide[3], tankName, tankMark, lavPlate, dials, radio, crack, shard, badge[13];
  static std::string serial(Rng &r, const char *f);




  static void paint();



























































































































































































































































































































































































};
// ---- printing for the police: the helicopter, the armoured trucks, the barriers ----
struct LawSigns {
   static vec4 side, tail;
  static void paint();



};
