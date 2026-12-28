#pragma once
// ============================================================================
//  16c. RIDING THE BUS
//     He waits at a stop, the bus stops for him, he gets in at the front, pays,
//     sits down or stands, looks out, rings, and gets out at either door. The
//     mode is PM_RIDE: his place is one inside the bus (l), whoever drives it.
//     Others get in and out as well. The card at the stop and the one on board
//     are drawn here; looking up routes and trips is bus_page.h.
//     Fare: 3.50 in cash, good for 90 minutes on any bus (London Transit,
//     www.londontransit.ca/fares-and-passes/fares, read 2026-12-25).
// ============================================================================
struct Riding {
  static constexpr double GOOD = 90 * 60;
  static constexpr int SEATS = 30;
  enum Does { WALK, SIT, STAND };
  bool on = false;
  uint32_t gen = 0;
  Does does = WALK;
  vec3 l;              // his feet, in the frame of the bus
  float yaw = 0;       // his, against that of the bus
  float ph = 0, sp = 0, t = 0;
  int seat = -1, door = -1;  // door: on his way out by 0 the front, 1 the rear
  std::vector<vec3> way;
  double paid = -1e18;  // until then he has a transfer
  bool coin = false;    // fifty cents left over from the last fare: he counts his money in dollars
  bool enter = false;  // F, this tick
  float go = 0;         // along the aisle by W and S
  float busYaw = 0, said = 0, out = 0;
  size_t told = 0;
  // the list on the card
  bool open = false;
  size_t at = 0;
  float openT = 0, cardA = 0;
  int stop = -1;  // the stop he stands at
  float stood = 0;
  float lingers = 0;  // seconds the clock and the buses still wait for him after he has left the pole: a door may open a way off
  uint32_t duty = 0;  // the bus he drives for his job
  int pole = -1;      // and which of its poles
  uint32_t toDoor = 0;  // he walks to the front door of that bus by himself
  float doorT = 0, doorD = 0;
  bool paces = true;  // for tests: false as among others, where no clock slows down for him
  bool slow = false;  // for tests: life's pace all the time

  static vec3 seatAt(int s);
  static vec3 doorAt(int d);
  static float floor_(float x);
  Buses::Run *bus();




  static Vehicle *car(uint32_t gen);




  static bool afoot();
  static Vehicle *car(const Buses::Run &q);



  static const Transit::Way &wayOf(const Buses::Halt &h);

  // ---- in and out ----
  bool pay(const char *no);










  void board(Buses::Run &q, const Vehicle &c);


  void enters(Buses::Run &q, const Vehicle &c);















  void choose(uint32_t seats);















  void leaveBy(int d);








  void toStreet(vec3 p, float y);




  void end();



  // Out of it at once, onto the pavement: when the bus is wrecked, before the game is put away.
  void drop();











  // ---- every tick ----
  void keys(const Input &in);




  void step(float dt);










  void ask(float dt);








  void ride(float dt);











































































































  Skel skel() const;








  bool view(View &v, float yaw_, float pitch, int mode, const Snap &s) const;






















  // ---- ahead to a stop ----
  std::vector<const Buses::Halt *> ahead(const Buses::Run &q) const;




  static size_t mineIn(const std::vector<const Buses::Halt *> &o);




  void list(Buses::Run &q);














  // The ride is over and he stands at that stop. Alone the clock goes on by it; among others it is everybody's.
  void rideTo(int s, double when, const TownStop *p);










  // ---- at a stop ----
  std::vector<Transit::Come> come;
  float comeT = 0;
  void wait(float dt);

























































  static void skip(int trip, int date, int k);








  // At the pole where the bus of his trip stops: E is for that, whatever shop is behind him.
  void planned();













  // He stands at the open door of a bus: then E is for that, wherever the pole is. Between it and a shop, or anything else that wants E, it goes by which way he looks.
  // From further along its side E takes him to that door.
  void boards(float dt);











































  // ---- others who get on and off ----
  struct Crowd {
    uint32_t gen = 0;
    size_t halt = 0;
    int off = 0, seats = 0;
    float t = 0;
    bool open = false;
    CastMember who[7];  // the first four get on, the others off
    bool in[7] = {};
  };
  Crowd crowd[4];
  void folk(float dt);


















































































  void flee(const Vehicle &c);

















  void draw(MB &b, const Snap &s, const View &v) const;




  // ---- on the screen ----
  void show(bool help);












































































  static void head(float x, float y, float w, const std::string &no, const std::string &to);





  static void foot(float x, float y, const char *e, const char *t_);







};
extern  Riding riding;
void busFlee(const Vehicle &c);
