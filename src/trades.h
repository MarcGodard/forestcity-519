#pragma once
// ============================================================================
//  11i. TRADES
//     Work with working vehicles, again and again and better with practice.
//     Trucking: a trailer is taken up and set down as in life, the tractor
//     backs under its nose; loads go from dock to dock, paid by the way, the
//     time and what the load has been through. Places and goods are the tables
//     below. City packs only; jobs are for his own game, others online would
//     not see the trailer.
// ============================================================================
struct Trades {
  enum Kind { HAUL, PLOW, TOW, BINS, FIRE, KINDS };
  // ---- kept in the save ----
  int done[KINDS] = {};
  float care[KINDS] = {1, 1, 1, 1, 1};  // how he has brought it in of late, 0 to 1
  long earned = 0;

  Rng r{(uint32_t)time(nullptr) * 31u + 11};
  int as = -1;  // the job he is on, below 0 none
  void reset(const int *d, const float *c, long sum);







  void drop();














  // T, and T again within four seconds.
  bool giveUp(const char *a, const char *b, float mark, float dt);







  // True while he sits in the truck of the job; else he is told where it is, and after a while it is over.
  template <class F>
  bool truckLost(const Vehicle *c, float dt, F &&fits) {
    if (c) return away = 0, true;
    away += dt;
    const Vehicle *b = nullptr;
    for (auto &q : cars.v)
      if (q.on && fits(q) && !q.wrecked && q.driver == DR_NONE && (!b || len(q.p - hero.p) < len(b->p - hero.p))) b = &q;
    if (away > 90) return failed("JOB OVER", "No truck, no work", .3f), false;
    gDash.timer = 90 - away;
    if (tractor() || plough() || packer() || wrecker()) {  // another truck for work: it has none for him as long as the first job is open
      static const char *JOB[] = {"The load", "The plow job", "The tow job", "The garbage round"};
      if (quitT <= 0) gDash.hint(std::string(JOB[as]) + " is still open.  T: give it up", .2f);
      return missions.noGoal(std::string(JOB[as]) + " is still open: go back to its truck"), false;
    }
    if (!b || len(b->p - hero.p) > 150) return missions.noGoal("Get back in the truck, or the job is over"), false;
    gDash.task = "Get back in the truck", gDash.goalOn = true, gDash.goal = b->p;
    return gDash.blip(b->p, 0x4aa8ff, BI_CAR, true), false;
  }
  void finish(int k, long sum, const std::string &word);






  std::string promoted(int k, int was) const;
  static Vehicle *of(Missions::Slot s);
  static vec3 ground(vec2 p);
  // How far he has come in a trade: 0 new, 1, 2, 3. Rough hands are not given the good work.
  int rank(int k) const;
  static const char *rankName(int n);




  // ---- vehicles that wait for whoever wants to work ----
  struct Stand {
    int kind;
    const char *map;
    vec2 at;
    float yaw;  // degrees
    unsigned col;
  };
  static const std::vector<Stand> &stands();


















  static const int STANDS = 48;
  Missions::Slot lent[STANDS];
  void init() const;


  static bool own(const Vehicle &c);
  static void clearAround(vec3 p, float yaw, int kind);



  // A vehicle at p as soon as the ground there is loaded; it takes the place of the farthest one if the list is full.
  static int put(int kind, vec3 p, float yaw, vec3 col);


















  void yards();



















  // ==== trucking ====
  struct Dock {
    vec2 p;     // where the middle of a trailer stands that is backed in, as Traffic::homeCars() has it
    float yaw;  // degrees, out of the wall
    const char *name;
    int hard;   // from which rank on
  };
  static const std::vector<Dock> &docks();







  struct Goods {
    const char *what;
    float frail, heavy, pays;  // what a knock does; tonnes more or less than sixteen for the trailer and what is in it, as a share of the whole rig; times the usual rate
    int rank;
  };
  static const std::vector<Goods> &goods();





  struct Load {
    int from = -1, to = -1, good = 0;
    float way = 0, fetch = 0;
    long pay = 0;
    vec3 a, b;  // the lane before each
  };
  std::vector<Load> board;
  std::future<std::vector<Load>> seek;
  Load load;
  Missions::Slot rig;  // the trailer of the job
  int st = 0, tries = 0;  // 0 to fetch, 1 under way
  float clock = 0, whole = 0, shape = 1, away = 0, quitT = 0, sayT = 0, knockT = 0, lowT = 0, health = 1;
  bool back_ = false;
  Missions::Slot spared_;
  uint32_t spared = 0;  // gen of the trailer just let go: it does not catch again before he has pulled out
  float wait = 0;       // seconds left of the work with legs and hoses
  bool raise = false;   // which work that is

  static vec2 outOf(const Dock &d);
  static Vehicle *tractor();

  // Trailer and tractor by hand, on a job or not.
  void couple(float dt);








































































  int told = 0;
  float still = 0;
  float stood(float dt);

  // How a trailer stands to a place at a dock, as the driver sees it.
  struct Lie {
    float gap, off, bend;  // metres to the wall; to the passenger side of the middle; radians
  };
  Lie lie(const Vehicle &t, const Dock &d) const;





  bool home(const Vehicle &t, Lie *o) const;





  // The place at the wall is his: the town's own trailer does not stand there.
  void hold(const Dock &d);










  Vehicle *fetchable();















  // ---- the load board ----
  static bool lowOn(const std::vector<RoadMap::Leg> &w);




  static float length(const std::vector<vec3> &w);




  static vec3 laneBy(const Dock &d);





  void ask();










































  bool asked = false;
  float askT = 0;
  void offer(float dt);


















  static std::string far_(float m);
  void page();







#include "trades_plough.inc"
#include "trades_tow.inc"
#include "trades_repo.inc"
#include "trades_bins.inc"
#include "trades_fire.inc"
  void take(int k);
















  void failed(const char *a, const std::string &b, float mark);






  void hurt(float by);
  void haul(float dt);












































  static std::string low(const char *s);




  // Called when the trailer of the job stands alone again.
  bool finished();














  void feel(const Vehicle &c, const Vehicle &t, float dt);




















  // A truck of four metres and a bridge that is lower.
  void warn(float dt);

















  // ---- every tick ----
  void step(float dt);













  void job(float dt);







};
extern  Trades trades;

void tradeTake(int k);
static const bool gHallsKnown = (fires.hall = Trades::hallAt, fires.nearestHall = Trades::hallNear, Trains::engine = [](vec3 p, float flames) { return fires.call(p, flames); }, true);
