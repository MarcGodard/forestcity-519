#pragma once
// ============================================================================
//  18. MISSIONS
//      Twelve jobs that lead into one another, and the machinery they share:
//      the cast, talking scenes, mission cars, computer rivals and races.
// ============================================================================

enum CastId { C_DEX, C_MINA, C_MURRAY, C_LORRAINE, C_MO, C_VIC, C_CHIP, C_LOTT, C_BEA, C_DOT, C_FAY, C_FARE, C_ROLES };
extern  const char *CAST_NAME[C_ROLES] ;
static constexpr int C_STORY = 100;  // from here on people of stories.h, sixteen numbers for each story
       Look storyLook(int who);
       const char *storyName(int who);
       bool playKeys(const Input &in);  // plays.h: a game on a panel has the keys
const char *castName(int who);
Look castLook(int who, uint32_t seed = 0);















































































































































// Somebody with a part to play. He keeps a short diary of where he was, so that replays show him there.
struct CastMember {
  struct Past {
    float t;
    vec3 p;
    float yaw, sp, ph;
  };
  bool on = false, vanish = false;
  int who = 0, pose = 0;  // pose: PoseKind he holds while he stands
  int hold = 0;           // what his hands do then, see Hold: HD_HAIL waves, HD_DANCE dances
  Look look;
  vec3 p, to, home;
  float yaw = 0, face = 0, sp = 0, ph = 0, pace = 1.7f, stuck = 0;
  std::vector<Past> past;
  int tick = 0;
  void put(int w, vec3 at, float y, uint32_t seed = 0);







  void step_out(vec3 at, float y);




  void walk(vec3 q, float v = 1.7f, bool gone = false);





  bool there() const;
  void step(float dt);











































  void draw(MB &b, const Snap &s, const View &v, bool talking) const;
































};

// Somebody at the wheel of a mission car. Far from the player, where the streets are not loaded, the car glides along its route instead of being simulated, and
// one that is stuck out of sight gets free the same way.
struct Driver {
  Pilot ai;
  std::vector<vec3> way;
  size_t k = 0;
  bool ghost = false;
  float v = 0, ghostT = 0, still = 0;
  int tick = 0;
  bool land = true;
  static bool loaded(vec3 p);





  void drive(Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt);




































































};

struct Race {
  struct Foe {
    int slot, at = 1, place = 0;
    float top;
    Driver d;
    bool in = false;
  };
  std::vector<vec3> gate;
  std::vector<Foe> foe;
  int at = 1, laps = 1, home = 0, place = 1;
  float t = 0, count = 3.6f, R = 10, liftT = 8;
  bool over = false;
  struct Mark {
    vec3 p, d;
    int at;
  };
  std::vector<Mark> trail;  // where the player drove, every eight meters, and the gate he was heading for
  vec3 g(int i) const;
  int last() const;
  float along(int i, vec3 p) const;  // how far somebody is who makes for gate i
};

struct Def {
  const char *name;
  int who;
  vec3 at;
  float yaw;
  int need[3];
  long pay;
  bool phone;
  const char *call;
};
// ---- the jobs: who gives them, where he stands, what must be done before ----
extern  const Def DEF[12] ;
static const int DEF_N = sizeof DEF / sizeof *DEF;
// Places the jobs use.
extern  vec3 AT_RIDE;  // where what he owns waits
extern  float YAW_RIDE ;
extern  const vec3 AT_POUND, AT_MURRAY, AT_GT, AT_COINS, AT_OFFICE,
    AT_BINGO, AT_LIMO, AT_BUS, DECK_END, AT_TURN, AT_CLIFF,
    AT_RIVER;
extern  const vec3 DROPS[5] ;
extern  const float DROP_T[5] ;
// What Murray sells, one thing at a time. It waits at the barricade outside home, and there is another one whenever he comes back without it.
static const struct {
  int kind;
  long price;
  unsigned col;
  const char *line;
} STOCK[] = {
    {VK_SPORTBIKE, 3000, 0x1c5ad8, "Never raced. It says so on the trophy. It's outside your place."},
    {VK_MUSCLE, 7000, 0xe8641a, "It gets nine miles to the gallon. Downhill. It's outside your place."},
    {VK_SPORT, 14000, 0x17181c, "Black, quiet, and the radio only plays the police. It's outside your place."},
    {VK_BUS, 40000, 0xf5b52a, "A bus. You bought a BUS. Kid, I have never been so proud. It's outside your place."},
};
static const int STOCK_N = sizeof STOCK / sizeof *STOCK;
extern  const vec3 FLEET[6] ;
extern  const std::vector<vec3> RUN_BIKES ;
extern  const std::vector<vec3> RUN_CARS ;

struct Missions {
  enum { TAXI = 20, VIGIL, STREET, CROSS, TRICKS, BUS, GIG = 40, TRADE, STORY };  // GIG: an order of the phone, see gigs.h. TRADE: see trades.h; STORY: a chapter, see stories.h
  int cur = -1, st = 0;
  float t = 0, total = 0;
  bool fresh = false, enter = false;
  uint32_t done = 0;
  int failed = -1;
  float failT = 0, restT = 0;
  bool story = false;
  int calls = 0;
  struct Slot {
    int i = -1;
    uint32_t gen = 0;
  };
  Slot car[12];
  CastMember act[8];
  Race race;
  Driver drv[8];
  float num[8] = {}, nurseHp = 0, tipT = 0, stuckT = 0;
  int nurseV = -1, pull = -1;
  std::vector<int> goons;
  vec3 mark[4];
  int cnt = 0;
  Rng r{2002};
  // a talking scene: the player stands still, the camera cuts between the speakers
  struct Beat {
    int who;
    const char *text;
  };
  std::vector<Beat> scene;
  size_t beat = 0;
  float beatT = 0, beatD = 0;
  int with = 0;
  std::function<void()> after;
  bool ask = false;  // the phone waits for an answer: E is for it, also at a pump
  bool own = false, rerun = false, face = false;  // rerun: a second try, which skips the opening scene. face: the camera is about to turn to the next goal
  struct Call {
    float t;
    int who;
    const char *text;
  };
  std::vector<Call> call;
  float ring = 0;
  Look dex;

  void init();
  // ---- what the scripts are written with ----
  void next(int s = -1);




  void say(int who, const char *s);
  void phone(int who, const char *s, float in = 0);
  void task(const std::string &s);
  void goal(vec3 p, const std::string &s, float R = 3, bool light = true);






  static void hint_(const std::string &s, float d = 5);
  vec3 mine_right() const;
  void noGoal(const std::string &s);



  bool at(vec3 p, float R) const;
  bool driving(int kind) const;
  Vehicle *mine() const;
  Vehicle *veh(int k) const;



  bool lost(int k) const;
  bool aboard(int k) const;
  // Puts a mission car in its place as soon as the streets there are loaded. Null until then.
  Vehicle *need(int k, int kind, vec3 p, float yaw, vec3 col = {-1, 0, 0});

























  // A car that has to last: it keeps its wheels, and only share f of any damage counts. `last` remembers its health.
  static void tough(Vehicle *c, float f, float &last);







  // The same for whatever the player drives on a job, so that one bad corner does not cost him the evening.
  void nurse(float f);






  bool dead(int k) const;
  static vec3 nearSpray();





  // How hard the player ran into mission car k in this tick, m/s. Ramming hurts these more than it hurts the rest of the city.
  float rammed(int k) const;







  void show(int k, unsigned col, int icon, const char *name = nullptr);


  // Mission car k is where he should be: points him back to it when he is not aboard.
  bool atWheel(int k, const char *what);








































  void talk(int slot, std::vector<Beat> b, std::function<void()> then = nullptr);














  bool talking() const;
  // Sees the keys before the player does. True while his hands are tied.
  bool keys(const Input &in);
















  bool reach(int i) const;




  // beside car i, and it can be got into

  // The last good moment of a long job: T goes back to it, in the same car.
  struct Save {
    int m = -1, st = 0, kind = 0, cnt = 0;
    vec3 p, col;
    float yaw = 0, heat = 0, health = 1, num[8] = {};
    int slot = 0;
  } save;
  void keep(int slot = 0);















  void resume();















  void begin(int m, bool place, bool again = false);

















































  int goon(vec3 p, float yaw, float hp = .35f);




  // one of Lott's Boot Boys, on guard until roused
  void clean();




















  // It is done: the credits roll beside whatever he does next (Front::credits), the limousine comes home, and from now on the block pays rent.
  void finale();





  void park(int kind, unsigned col);


  // his from now on, and outside home
  void fetch(size_t i);










  void pass(const char *last = nullptr);















  void fail(const std::string &why);













  bool open(int m) const;







  // ---- races ----
  // Gates of a street race are pulled onto the lane that leads the right way.
  void raceStart(std::vector<vec3> gates, int laps, float R, bool lanes = true);












  void raceFoe(int slot, float top);





  // Off his wheels for too long, or they lie in the river: back to the last gate with another set of the same.
  void regate();






















  // 0 on the way, 1 finished; race.place tells how. Rivals wait for a player who falls behind and hurry after one who leads.
  int raceStep(float dt, const char *what);
























































































  // ---- what is on offer while nothing is running ----
  CastMember host[DEF_N];
  uint32_t told = 0;
  float callT = 0, awake = -1, bell = 0, rangT = -9, giftT = 0;
  Slot gift;
  std::vector<uint32_t> bought_;  // the cars he owns, as they have stood outside his place
  bool his(const Vehicle &c) const;
  bool giftGone = false;
  int bought = 0, garage = VK_SPORT;
  unsigned garageCol = 0xd8201a;
  std::vector<std::pair<int, unsigned>> owns;
  std::vector<Custom> dress;  // what the custom shop has done to each of them
  void wear(int i, const Custom &c, vec3 col);






  size_t pick = 0;
  bool pitched = false;
  float roll = -1;
  int dawn = 24;
  std::vector<int> wanted;
  long shift = 0;
  int streak = 0, level = 0;
  float best = 0;
  uint32_t beaten = 0, raced = 0;
  std::string where;
  void script(float dt);
  void side(float dt);
  void offers(float dt);
  void idle(float dt);
  void sideBegin(int kind, int n = 0);
  void quit(const std::string &why);







  vec3 kerb(vec3 c, float r0, float r1);
  void taxi(float dt);
  void fareLeaves();
  struct BusRun {
    struct Offer {
      int line, stop, date;  // date: of the timetable, stop: to begin at
    };
    std::vector<Offer> near;  // best first
    size_t pick = 0;
    struct Stop {
      vec2 p, d;  // d: the way its street goes there, none: not known
      std::string name;
      double dep;
    };
    std::vector<Stop> stops;
    std::string name;
    int trip = -1, date = 0;  // of the timetable
    int line = -1, stop = 0, aboard = 0, on = 0, off = 0, served = 0;
    float ease = 1, wait = 0, still = 0, shout = 0, hp = 1, close = 1e9f;  // ease: how the ride has been, 1 smooth; close: how near he has been to this stop
    vec3 was, wayside;
  } bus;
  void busLines();
  void busDuty(const BusRun::Offer &o);
  bool busNext(int from);
  void busShift(float dt);
  void vigil(float dt);
  void gig(float dt);
  void gigIdle(float dt);
  void trade(float dt);
  void gigOver(bool dead);
  void tale_(float dt);
  void taleAgain();
  void street(float dt);
  void cross(float dt);
  void tricks(float dt);
  void yard();
  void step(float dt);
  void sceneStep(float dt);







































  // After a scene and at the start of a second try he looks down the road he has to take.
  void look(vec3 to);















  vec3 headOf(int who, vec3 *f = nullptr) const;









  static vec3 game_head();




  // Last word on the camera: talking scenes, the jump camera and the dip to black.
  void film(View &v) const;
























































  void draw(MB &b, const Snap &s, const View &v);








};
extern  Missions missions;
extern  bool gStory ;  // gStory: the first call comes by itself
// ---- the twelve jobs, stage by stage ----
// Each case runs every tick while its stage lasts; `fresh` is true on the first one.














































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































// ---- work for anybody, any time: cab fares, police work, races, laps, tricks and the export list ----
struct RaceDef {
  const char *name;
  int kind;
  float top;
  int laps;
  long purse;
  float yaw;
  std::vector<vec3> gate;
};  // kind: the vehicle everybody rides
extern  RaceDef RACES[4] ;
static const int RACE_N = sizeof RACES / sizeof *RACES;
struct TrickDef {
  const char *name;
  vec3 p;
  float r, time;
  long score, pay;
  const char *level = "";  // told before he starts
};
static const int SPOT_MAX = 16;
extern  TrickDef SPOTS[SPOT_MAX] ;
extern  int SPOT_N ;  // a real city has as many as it has skate parks, see town_places.h
// In a real city: small parks are for a first try, big ones and the deep bowls for who can do it.
void spotLevel(TrickDef &d);







static const struct {
  int kind;
  const char *what;
} LIST[] = {{VK_SPORT, "a sporty one (Vesper GT)"},
            {VK_LIMO, "a long one (limousine)"},
            {VK_MUSCLE, "a loud one (Bandit 427)"},
            {VK_POLICE, "something with a siren"},
            {VK_CHOPPER, "two wheels, big heart (Night Shift)"},
            {VK_VAN, "a van. any van"},
            {VK_BUS, "a bus (long story)"},
            {VK_TRUCK, "a truck. with a hat"}};
static const int LIST_N = 8;
extern  vec3 LAP_AT;

// A free place to stand on a pavement between r0 and r1 metres away.












































// The shift ends with somebody in the back: he gets out where the cab stands.












































































































































































// ---- a city bus on a real line, stop after stop: a trip of the timetable that is on its way here now (transit.h), or without one a line of the pack (tools/city_bus.py) ----































































// The next stop from this one on where somebody waits or wants to get off. False: that was the last.




























































































































































































































































































// In the dark while the grid lines up the traffic is laid out anew (last), as thin as a race wants it.


























































































































// Lorraine takes any car that is on her list, whenever it rolls into the yellow bay.










































































// Nothing is running: people who have work stand about, phones ring, and whatever he sits in may be worth a living.


































































































































































































































