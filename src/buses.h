#pragma once
// ============================================================================
//  16b. BUSES THAT RUN THEIR LINES
//     Which bus is where follows from transit.h and the clock. Those near the
//     player are drivers of Traffic (Agent::bus is their place in run) who know
//     their way street by street and their stops; they hurry a little when they
//     are late, dawdle when early and wait at time points. On plazas and
//     campuses, where the pack has asphalt but no lanes, they follow a line of
//     their own (Traffic::T_YARD).
//     Alone the clock goes twenty times as fast as life and a bus does not: then
//     there are as many as the timetable has at one moment, with the right signs
//     in the right streets, and as soon as he waits at a stop or rides, the
//     clock goes as in life (Env::calm) and they are on time.
// ============================================================================
       void busFlee(const Vehicle &c);  // riding.h
struct Buses {
  static constexpr float NEAR = 385, GONE = 430, POLE = 1.45f;  // NEAR, GONE: wide enough apart for a street he can see all along, where one may appear beyond Traffic::SIGHT only. POLE: the front axle past the place of a stop when the door is at its pole
  using Agent = Traffic::Agent;
  struct Halt {
    int stop, trip, k, item;
    float m;          // where its front axle stands
    double arr, dep;  // on the clock of Transit::now()
    bool time, on, off, first, last;
  };
  struct Run {
    bool on = false;
    uint32_t gen = 0;
    int ag = -1, trip = -1, date = 0;  // the last trip its way has been laid for
    std::vector<int> item;             // as in Transit::Way
    std::vector<float> base, enter, half;  // half: length of that item
    std::vector<uint8_t> ok;           // from which lanes it can go on, by place among those of the street, 128 the one in the middle
    std::vector<Halt> stop;
    float len = 0, m = 0;              // m: how far its front axle is
    size_t it = 0, next = 0;
    double clock = 0;                  // its own, see top
    float late = 0, dwell = 0, need = 0, open = 0, held = 0, blocked = 0, stuck = 0, still = 0, creep = 0, dares = 0;
    float side = 0, sideT = 0, passed = 0;  // on a plaza: how far left of its line it goes round something, and wants to
    // dares: seconds left to go across whoever comes, after long waiting; stuck: seconds in a lane that does not go its way; still: seconds it has stood other than at a stop
    bool here = false, going = false, serve = false, asked = false, bell = false, keep = false, clear = true, turns = false;  // turns: far too late, it goes back from here; here: stands at its stop; bell: somebody on board wants out; keep: the player is on board or about to be
    vec3 slip;                         // off its line on a plaza, and how far that has worn off
    int aboard = 0;
    const Halt *to() const;
  };
  std::vector<Run> run = std::vector<Run>(96);
  std::vector<std::vector<int>> lanes;  // of each half, from the middle outwards, without the one to turn left from
  std::vector<std::pair<int, int>> active;  // trips under way and their dates
  std::set<std::pair<int, int>> gone;       // whose bus is wrecked or stolen
  std::set<std::pair<int, int>> called;     // which have been at the pole he stands at
  double lookT = -1e9;
  long tick = 0;
  int waiting = -1;  // the pole he stands at, of townStops()
  static int poleId(const Halt &h);
  bool follow = false;  // he goes by a plan of the page, see bus_page.h
  struct Mine {         // the ride of it that is on, or comes next once he stands at its stop
    int from = -1, to = -1, trip = -1, date = 0, a = 0;
    double dep = 0;
    vec3 pole;
  } mine;
  bool comes() const;





  bool serves(const Run &q) const;





  Rng r{4711};

  bool tell = false;  // for tests: why one is gone
  void say(const char *why, const Run &q, const Agent &a) const;




  static uint32_t hash(uint32_t a, uint32_t b);
  static int halfOf(int l);
  static int bit(int l);
  void init();




  Run *of(const Agent &a);

  static bool seen(vec3 p, float reach);

  // ---- laying its way ----
  void add(Run &q, const Transit::Way &w, int trip, int date);
















































  void fit(Run &q);






























  void more(Run &q);






  // ---- where it is ----
  float metre(const Run &q, const Agent &a) const;





  float along(const Run &q, size_t i, int l, float m) const;
  // A point of its line on a plaza, or of the lane where that leaves or joins the street.
  vec3 raw(const Run &q, float m) const;










  vec3 line(const Run &q, float m) const;




  // Nobody comes along the street so near that it could not turn out of it, or into it, there.
  bool free(const Run &q, vec3 at, const Agent &me) const;














  // ---- the timetable near him ----
  static bool steady();
  bool under(int t, int date) const;






  static size_t lastOf(const Run &q, int t);





  static bool street(int t);  // begins at a kerb, where nobody can wait for long
  static double begins(int t);




  void look(double now);











  // The first trip of the day: how it comes to its first stop, over the streets that lead there, the straightest each time.
  Transit::Way from(int t, float most) const;























  bool spawn(int t, int date, double now, bool open);

























































  void sign(Run &q, uint32_t seats);





  const Agent *lanePut(int k, float m, bool open);














  const Agent *yardPut(int k, bool open);




















  void around(bool open);



















  // ---- every tick ----
  void step(float dt);
















  // At which of its stops does it stop? Where somebody waits or wants out: hardly ever at all of them.
  bool wants(const Run &q, const Halt &h) const;






  bool awaited(const Run &q) const;




  void drive(Run &q, int k, double now, float dt);









































































































  // Cars that wait for each other for ever would hold it up for ever: one of them that nobody sees goes, the one furthest on first.
  void loosen(int me);













  void pass(Run &q);










  bool find(Run &q, const Agent &a) const;






  void leave(Run &q, Agent &a);




  static void empty(uint32_t gen);



  struct Had {
    uint32_t gen = 0;
    int trip = -1, date = 0;
  } had;  // the bus he took from its driver, and what it was doing
  void taken(int trip, int date);




  void astray(Run &q, Agent &a);












  // ---- lanes and stops, for ponder() ----
  bool mind(int i, float dt);





















































  int way(const Agent &a, int slot);























  float goes(const Agent &a, float post) const;






  // ---- where there are no lanes ----
  void yard(int i, float dt);





































































































};
extern  Buses buses;
int busWay(const Traffic::Agent &a, int slot);
float busGoes(const Traffic::Agent &a, float post);
bool busMind(int i, float dt);
void busYard(int i, float dt);
float busHold(const Traffic::Agent &a);



void busBack(Traffic::Agent &a);




bool busCreeps(const Traffic::Agent &a);
void busStep(float dt);
void busFill();




