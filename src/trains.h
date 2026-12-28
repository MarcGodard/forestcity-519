#pragma once
// ---- trains of a city pack -----------------------------------------------------
// Where every train is follows from the day and hour of Env::railHour() alone, so a replay, and everybody in a shared world, sees the same one. The lines are found by walking along the
// tracks of the pack. The gates of the level crossings (kit_rail.inc builds the posts), the traffic in front of them, bell and horn follow from the trains.
struct RailRide {  // the train he is on, see rails.h: how (0: none), which run on which line, and the car
  int on = 0, id = 0, line = 0, car = 0;
};
extern  RailRide gRail;
struct Trains {
  static constexpr float LOCO = 22, CAR = 18, NEVER = 1e9f;
  static const int STAGE = 6;  // which car of the holiday train opens
  enum Kind : uint8_t { FREIGHT, COACHES, HOLIDAY };
  struct Line {
    std::vector<vec3> p;   // tops of the rails, in the order trains run
    std::vector<float> d;  // metres along
    float ref = 0, v = 11;  // ref: the place the times of the table are for
    float len() const;
  };
  // What runs. The clock of the game goes 20 times as fast as life (an hour is three minutes) and trains move in real seconds, so the table keeps the hour of a train and not its
  // journey (among others, where the clock is that of life, trains keep this fast day for themselves: Env::rail): passenger trains stand at the station from their arrival to their departure by the game's clock, which is 15 to 30 seconds. Freight has no public times; it is
  // spread by hand so that trains on one track keep apart. As many as in life where that leaves room: ten a day over Richmond Street is one in seven minutes of play. The 52 a
  // day of the main line past the station would never open a gate, so 24 of them run.
  // Passenger times: the open schedule of VIA Rail (GTFS, November 2026 to March 2027). GO trains stopped coming in October 2023. Freight a day and speeds: Transport Canada,
  // Grade Crossings Inventory 2023: Richmond Street 10 at 25 mph, the main line 52 at 50 mph (36 west of the station), Oxford Street East and Highbury 8 at 35 mph, Horton
  // Street 6 at 10 mph and further south 25 mph.
  enum Way { CP, WEST, EAST, NORTH_W, NORTH_E, SOUTH, WAYS };  // CP: over Richmond Street. WEST, EAST: the main line. NORTH: the line over Oxford Street East and Highbury, on from or to the
                                                               // main line. SOUTH: to St. Thomas
  struct Entry {
    Way way;
    float at, off;  // hours: at the reference, and when it leaves; off 0: runs through, below 0: stands across the street for that many real seconds and backs up meanwhile
    int no, cars;   // number of a passenger train
    const char *to;
  };
  static const Entry *plan(int &n);












  static constexpr float FEAST = 20.75f;  // when the holiday train stands across Richmond Street
  struct Train {
    int line, id, entry = 0;
    float head, v;
    int locos, cars;
    Kind kind;
    float mid(int i) const;
    float tail() const;
    int n() const;
  };
  struct Cross {
    vec3 p, f;  // f: along the road
    float half, hw, shut = 0, gate[2] = {5, 5}, post[2] = {};  // gate: how far off, from where f points in [1]; post: how far aside, 0 none
    bool bare = false;  // the pack has none here, though road and track meet: post and cross are drawn as well
    std::vector<std::pair<int, float>> on;  // line, metres along it
    bool was = false;
    float ring = 0;
  };
  std::vector<Line> line;
  std::vector<Cross> cross;
  float same[WAYS][WAYS];  // what to add to a place on the second line to have it on the first, NEVER when they share no rails
  struct OnLane {
    int first;
    float second, stop, clear;  // where to stop before it, and how far behind its middle a car is out of the way
  };
  std::vector<OnLane> lanes;  // by lane: the crossing on it and where, -1 none
  static const int MOST = 64;
  Train run[MOST];
  int runs = 0;
  bool built = false;
  long tick = 0;
  int said = -1;  // a crossing whose gates have just begun to fall near him: somebody says something, see wildlife.h
  float lastHead[8] = {};
  int lastId[8] = {};
  float clatter = 0;

  // ---- the lines ----
  static float gap(vec3 a, vec3 b);
  static std::vector<vec3> trace(vec2 at, vec2 to);












































  static size_t nearPoint(const std::vector<vec3> &w, vec2 at);






  void add(const std::vector<vec3> &way, vec2 ref, float v);
























  // Streets that meet the tracks where the pack has no crossing, as downtown, where the real ones dip under the main line and those of the pack do not.
  void bare();





































  void build();












































































  // ---- the timetable ----
  static bool feastDay(int day);




  // Metres from where it stands, t real seconds after it came to a stand, dw how long it does.
  static float halting(float t, float v, float dw, bool back);







  // ---- a train that has been shot at ----
  // The table stays what it is for everybody. A train that brakes only loses time on it, as long as he plays alone: all of it follows from the moment it was hit, so a replay shows the same.
  static constexpr float BRAKE = 1.1f, STAND = 75, START = 34;  // m/s2 of an emergency stop; seconds it stands and takes to get going again
  struct Mark {
    int car;
    vec3 p, n;  // in the frame of that car
    float r, t;  // t: when, a replay begins before it
  };
  struct Hurt {
    int id = -1, line = 0;
    std::vector<double> stop;               // when the brakes went on, in hours of the rail clock
    std::vector<Mark> mark;
    std::vector<std::pair<int, float>> burn;  // car, seconds of smoke left: over 25 there are flames
    bool rung = false;                        // the fire engine has been sent for
  };
  std::vector<Hurt> hurt;
  static  uint32_t (*engine)(vec3 p, float flames) ;  // sends one there: set to Fires::call() where fire.h is known
  struct Struck {
    int run = -1, car = 0;
    vec3 p, n;
  };
  const Hurt *woundOf(int id) const;




  static float lost(float t, float v, float &rate);









  // How far a round gets before it goes into a train, or best.
  float ray(vec3 o, vec3 d, float best, Struck *hit = nullptr) const;



















































  // A round has gone into a car. size 0 a bullet, .3 one of 25 mm, 1 a shell.
  void struck(const Struck &s, float size);




















  void smoulder(float dt);




















  void table(float hour);





























































  vec3 on(const Line &l, float s) const;





  struct Pose {
    vec3 c, f;  // f: along, with its rise
  };
  Pose pose(const Train &t, int i) const;





  static float dist(const Line &l, vec3 p, float &s);





  // Gates begin to fall 14 s before the engine and rise behind the last car.
  float shutAt(const Cross &c) const;










  // ---- what others ask ----
  // For a driver whose bumper is at s on the first of his next lanes: metres to where he has to stop, NEVER when he need not. gapTo, vTo: of who drives ahead: nobody waits on the
  // rails for a queue to move.
  float halt(const int *plan, int n, float s, float v, float gapTo, float vTo, float body) const;
















  bool on(int id, float a, float b) const;


  // Metres somebody on this lane can go back before he is on the rails. rear: where his back is.
  float behind(int id, float rear) const;




  // The train that keeps a crossing shut. left: real seconds until its last car is over, below 0 when it stands.
  const Train *blocks(const Cross &c, float &left) const;







  static const Entry *nextOut(float hour);







  bool bars(vec3 p, vec3 dir) const;






  // Is there a train within r of p? out: the way out of it. front: before the engine. V: how fast it goes, along f.
  bool touch(vec3 p, float r, vec3 &out, bool &front, vec3 &vel) const;

















  static int nearest(const Train &t, float s);



  bool close[MOST] = {};
  float nearS[8] = {}, nearD[8] = {};

  // ---- each tick, before the vehicles move ----
  void step(float dt);





























  // Over the rails: a clunk and a small kick for every axle, by speed and by the state of the crossing. The rest is the springs' work, see underWheel(). For two wheels it is noise and a
  // shake: they follow the ground stiffly, and a bump of 3 cm would throw them.
  void rattle(vec3 me);





















  static constexpr float dt_ = 1 / 120.f;
  // He is out from under it. Counts on the far side of a moving train, once for each.
  void through(const Vehicle &c);












  void sounds(vec3 me, float dt);





























  // Between the wheels of a wagon there is room for a car lower than its floor.
  static constexpr float BOGIE = 4.3f, FLOOR = 1.10f;  // metres from the end of a wagon to where its wheels end; above the rails, which lie 4 to 10 cm above the road
  static bool low(const Vehicle &c);
  static float top(const Vehicle &c);




  int beneath = 0, side_ = 0, over_ = -1, paid = -1;  // his car: ticks since it was last under a wagon, counted down; the side it came from; which train; the last one that paid
  float pressed = 0;  // how far the floor has pushed his roof in on this pass
  // There is a hand of air at best, and nobody comes over the rails that level: it always takes some roof along, and more when the springs lift him. He can drive on.
  void roof(Vehicle &c, float high);





















  // Hit by thousands of tons: the whole side that is struck goes in, not one spot of it. dir: the way it is pushed, wide: half the width that is struck. Over 40 km/h nothing of it drives on.
  void crush(Vehicle &c, vec3 at, vec3 dir, float wide, float bang);

























  // Whatever stands on the rails is thrown aside; whoever drives into the side of a train stops there.
  void shove(const Train &t, vec3 me);






































































  // ---- what they look like. Origin on the rails, x forwards ----
  enum { M_LOCO, M_LOCO2, M_BOX, M_TANK, M_HOPPER, M_FLAT, M_COACH, M_COACHIN, M_COACHLIT, M_LAMPS, M_LAMPS2, M_OPEN, M_ALL };
  GpuMesh mesh[M_ALL];
  bool shaped = false;
  // Which wagon car j of a freight train is, and in what colour.
  static int lookOf(const Train &t, int j, int *paint = nullptr);





  static void under(MB &m, float L, bool engine = false);






















  static void bulb(MB &m, vec3 p, unsigned c, float r);



  void shape();































































































































































  void draw(MB &b, const Snap &s, const View &v);






















































  // Places as in townRailCross(), kit_rail.inc.
  void gates(MB &b, const Cross &c, float shut, float t);










































};
extern  Trains trains;
