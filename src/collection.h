#pragma once
// ============================================================================
//  COLLECTION DAY
//     What stands at the kerb of the side streets on the day it is fetched, the
//     two trucks that come for it and the people on their steps. As in London
//     since 2024 and 2026: green bins and blue boxes every week, garbage every
//     second one, out by seven in the morning and not before six the evening
//     before. A split truck takes garbage and green bins, another the blue boxes.
//     The city's six zones are not drawn: each square of 900 m has its weekday.
//     Trucks are Agents of traffic.h, the crew are puppets of street_life.h.
//     What is out follows from place and day, so that all in one world see it;
//     which of it has been fetched is everybody's own.
// ============================================================================
enum Refuse { RF_BAG, RF_CAN, RF_GREEN, RF_TINS, RF_PAPER, RF_CAN0, RF_BLUE0, RF_N };  // the last two empty; a green bin looks the same with its lid shut

// One of them on its foot, its handle or longer side along z.
void refuse(MB &b, int kind);






































































struct Rounds {
  enum State : uint8_t { OUT, HELD, DONE, GONE, FLY };  // full at the kerb; in somebody's hands; empty again; no more; hit by a car
  struct Item {
    uint8_t kind = 0;
    State st = OUT, was = OUT;  // was: before it flew, or if he let go of it now
    bool his = false;           // somebody of the crew has his eye on it
    vec3 p, v, home;
    float yaw = 0, tilt = 0, spin = 0;
  };
  struct Set {  // what one house puts out
    vec3 p, along;
    int lane = -1, n = 0;
    float s = 0;
    uint32_t id = 0;
    int tile = -1, slot = -1;  // slot: its place in Snap::house
    bool shown = false, laid = false;
    Item it[6];
    float long_() const;  // half the row
  };
  // A truck and its crew are one thing. On the step a man is part of the truck, drawn with it (Vehicle::crew) and in nobody's way; he is one of the people of
  // street_life.h only from step to step. What parts him from the truck for good makes him somebody on the pavement, and the truck goes on without him.
  struct Man {
    enum { RIDE, OFF, GO, LIFT, HAUL, TIP, BACK, SET, HOME, UP };
    bool on = false;  // still of the crew
    Look look;
    int lk = 0, npc = -1, id = 0, st = RIDE, set = -1, a = -1, b = -1, take = 0;  // a, b: what he carries, items of that set
    float t = 0;
    vec3 from;
  };
  struct Duty {  // one truck: 0 garbage and green bins, 1 blue boxes. A truck that is none of the two has no crew and makes no stops
    uint32_t gen = 0;
    int ag = -1, lane = -1;
    float s0 = 0, s1 = 0, t = 0, pack = 0, stuck = 0;  // the houses it has stopped for; pack: how far the blade is, 0 at rest; stuck: seconds it has not got ten metres away from mark between two stops
    vec3 mark;
    bool load = false, stop = false, seen = false;  // stop: it stands before them; seen: he may see it, so nothing happens there without people
    Man man[2];
    int crew() const;
    bool off() const;
  } duty[2];
  struct Pose {  // where the truck is, with or without a slot in `cars`
    vec3 p;
    quat q;
    vec3 at(vec3 a) const;
    vec3 local(vec3 a) const;
    float yaw() const;



    static Pose of(const Traffic::Agent &a);



  };
  static constexpr float STOP = 40;  // seconds one stop may last before the crew goes back to the truck
  std::vector<Set> set;
  std::map<int, int> have;                  // tiles, and the day for which they were laid out
  std::map<int, std::vector<Set>> wish;     // by tile: what would stand there if no neighbour were in the way
  std::map<int, std::vector<Kit::Drive>> drive;
  std::map<uint32_t, double> fetched[2];    // house * 2 + truck: when, in hours. His own world and that with others: two calendars
  Rng r{8642};
  long tick = 0;
  double was = -1;  // the time of the last look at it, and in which world
  int wishDay = -1;
  bool wasLive = false, more = false;  // more: tiles still to lay out
  vec3 at{1e6f, 0, 0};
  int kept = -1;  // the kind of truck (0, 1) whose round the player drives, see trades_bins.inc: near keptAt nothing of it goes by itself
  vec3 keptAt;
  bool keeps_(const Set &o, int truck) const;
  // His round begins: what nobody was seen to fetch stands there again.
  void hold(int truck, vec3 p);









  int stops = 0, taken = 0;  // for tests, and off: no trucks
  bool off = false;

  // ---- the calendar ----
  // The day whose collection concerns this hour: from six in the evening on it is tomorrow's.
  static double hours();
  static int dayFor();
  static bool holiday(int day);




  static bool due(vec3 p, int day);




  static bool garbageWeek(vec3 p, int day);
  static bool sideStreet(int lane);





  static bool working();
  static float when(int lane, int truck);  // when a truck nobody saw has been there
  static int truckOf(int kind);

  // ---- what stands there ----
  // Where each house would put its things follows from the map and the day alone. Where two are in each other's way the one with the lower number has it, so
  // all players see the same, whichever way they came.
  const std::vector<Kit::Drive> &drives(int k);








  template <class F>
  static void round9(int k, F f) {  // the tile and those about it
    const int a = k % gTown.nx, b = k / gTown.nx;
    for (int j = std::max(0, b - 1); j <= std::min(gTown.nz - 1, b + 1); j++)
      for (int i = std::max(0, a - 1); i <= std::min(gTown.nx - 1, a + 1); i++) f(j * gTown.nx + i);
  }
  void ask(int tile);














































































  bool lay(int tile, int &work);
































  static void empty(Item &m);




  void fetch_(Set &o, Item &m);





  static float floorAt(vec3 p);



  void lie(Set &o);










  bool busy(const Set &o) const;





  static bool hidden(vec3 p);
  void layMore(int work);





  void keep();













































  // Full, nobody's yet, and still where it was put out. What a car has carried off lies there until the evening.
  static bool waits(const Item &m, const Set &o, int truck);
  static bool open(const Set &o, int truck);




  // The nearest houses get a place in every picture, so that a replay shows their things as they were then.
  void record();
















  void write(Snap &s);











  int left(int lane, int truck) const;





  // ---- the trucks ----
  // One of each about, begun where nobody sees it on a street that still waits for it.
  void send();





















  bool on(const Traffic::Agent &a) const;



  bool keeps(const Traffic::Agent &a) const;  // not to be taken away just because nobody looks, unless it is stuck
  bool slow(const Traffic::Agent &a) const;



  // Asked now and then while it drives: where to stop next. It pulls up just past the last of two or three houses, their things behind it.
  void next(Traffic::Agent &a);

























  // ---- the crew ----
  static vec3 stepAt(const Pose &c, int k);
  Look clothes();
















  Life::Npc *body(const Man &m) const;




  Item *held(const Man &m, int which);
  void letGo(Man &m, vec3 p);







  // He is of the crew no longer: from now on somebody on the pavement, who minds himself. angry: his truck has just been taken.
  void part(Man &m, const Pose &c, int w, bool scared, bool angry);
















  // All back on the truck at once, whatever they were at: when nobody can see it, or the clock has jumped.
  void recall(Duty &d, bool go = true);













  static bool walk(Life::Npc &n, vec3 to, float dt, float sp);










  // Round the corner of the truck, not through it.
  static vec3 round(const Pose &c, vec3 p, vec3 to);




  bool choose(Duty &d, int k, Man &m, const Pose &c);
























  static int grip(const Item &i, bool two);


  void act(Duty &d, int k, int w, const Pose &c, bool halted, float dt);


























































































































  // Can he see the truck, or any of the houses it stands before?
  bool watched(const Duty &d, vec3 truck) const;





  void shift(int k, float dt);





















































  // ---- when a car goes through it ----
  void hit(float dt);



































  void step(float dt);









  // Who stands on the steps. From the picture itself, so a replay shows them too.
  void riders(MB &b, const VehS &o, const Snap &s, const View &v, const vec3 &f) const;


















  void draw(MB &b, const Snap &s, const View &v);





































  static const Lines L_CREW;
};
extern  const char *const L_CREW_v[4] ;

extern  Rounds rounds;
