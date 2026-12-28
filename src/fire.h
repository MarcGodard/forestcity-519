#pragma once
// ============================================================================
//  11i2. FIRE
//     What burns, the water that puts it out, and the engines that come. A
//     blaze is a handful of hot points with fuel under them: they feed each
//     other, water where the stream lands cools them, what is wet burns no
//     more. The player's hose and monitor and those of a crew are the same:
//     numbers in the truck (Vehicle::jet), see fx_hose.inc for the stream.
//     Engines are sent for burning cars and bad crashes near the player, one
//     at a time. They do their way from the hall by the clock and appear on
//     the last two hundred metres of it. Jobs: trades_fire.inc.
// ============================================================================
struct Fires {
  enum Kind { CAR, BIN, GRASS, HOUSE, SMASH, OPEN };  // SMASH: a wreck that only smokes; OPEN: whatever somebody else has set down there, nothing is drawn for it
  static constexpr float TANK = 2270, HAND = 9.5f, GUN = 55, LINE = 52;  // litres; litres a second of a hand line and of the monitor (about life's 570 and 3300 a minute); metres of hose
  struct Spot {
    vec3 p;
    float heat = 0, fuel = 1, wet = 0;
  };
  struct Blaze {
    uint32_t id = 0;
    int kind = CAR, car = -1;
    uint32_t gen = 0;
    vec3 p, out{0, 0, 1};  // out: of a house, away from the wall
    std::vector<Spot> s;
    float t = 0, cold = 0, size = 1, rate = 1;  // cold: seconds since it went out; rate: how fast it eats
    bool his = false, met = false, called = false;    // called: by call(), whoever is after the player; of his job; an engine has been sent
    int tries = 0;
    float heat() const;




    float fuel() const;




  };
  std::vector<Blaze> all;
  uint32_t ids = 0;
  Rng r{(uint32_t)time(nullptr) * 17u + 3};
  Blaze *of(uint32_t id);




  static bool dry();  // grass burns only then

  // For everybody else: an engine for this place, and what it finds there. flames 0: it only smokes. car: which vehicle, if it is one. Gives the number of the
  // blaze (see of(); gone when it is out and forgotten), 0 if there is no room. One engine at a time: this one is next.
  uint32_t call(vec3 p, float flames = .8f, int car = -1);




  uint32_t light(int kind, vec3 p, float heat, int car = -1, vec3 out = {0, 0, 1});





































  vec3 at(const Blaze &b, const Spot &q) const;
  // Water arrives at p, so many litres. Returns how much of it fell on something hot.
  float douse(vec3 p, float litres);











  float tickT = 0;
  void burn(float dt);





































  void look(Blaze &b, float dt);


















  // What a stream does where it ends: every tick, for the hoses of this game.
  void water(float dt);
















  static void wet(vec3 p, float R_);








  // ---- the player: monitor from the cab, hose on foot ----
  static bool pumps(const Vehicle &c);
  static Vehicle *hosed();
  int was_ = 0;
  void letGo();





  static void shut(Vehicle &c);


  static void aim(Vehicle &c, float open, vec3 from, vec3 dir, float side);



  float sayT = 0;
  // How hard it pushes: a pump that has nothing left coughs.
  static float press(const Vehicle &c);
  void his(float dt);





























































  static bool hydrant(const Vehicle &c);




  float tapT = 0;
  uint32_t tapped = 0;
  void fill(Vehicle &c, float dt);






  // ---- the engine that comes ----
  bool (*hall)(vec3 p, float r) = nullptr;          // is there a fire station? Both from trades.h
  bool (*nearestHall)(vec3 p, float from, vec3 &at) = nullptr;
  struct Engine {
    enum { AWAY, GO, OUT, WORK, PACK, HOME };
    bool on = false;
    int st = AWAY, car = -1;
    uint32_t gen = 0, blaze = 0;
    float t = 0, still = 0, eta = 0, near_ = 1e9f, lag = 0;  // near_: how close it has come; lag: seconds since then
    vec3 to, home;
    std::vector<vec3> way;
    Pilot pilot;
    struct Man {
      int npc = -1, id = 0;
      float stuck = 0, away = 0, wait = 0;  // wait: for the next point of his trail; away: seconds since he was no longer doing as told: thrown down, or he had to jump
      std::vector<vec3> trail;    // how he got there, and so how he gets back
    } man[3];
    float block = 0;              // for how long the stream has ended right before the nozzle: a bus has stopped there, a post
    float hurtT = 0;              // for how long one of them has been on the ground
  } e;
  float seekT = 0, restT = 8;
  int sent = 0, done_ = 0, lost = 0;  // for tests
  std::atomic<float> slow{0};  // the longest look for a way, in ms
  static float wayLen(const std::vector<vec3> &w);




  std::future<std::vector<vec3>> job;  // the way there, looked for over the whole map: that is not for the thread of the game
  uint32_t jobFor = 0;
  vec3 jobHome, jobTo;
  void send(Blaze &b);
























  void found();









  void seek();















  Vehicle *truck();
  Life::Npc *body(const Engine::Man &m) const;




  static Look gear_(Look l);








  static float floorAt(vec3 p);
  bool walk(Engine::Man &m, Life::Npc &n, vec3 to, float dt, float sp);























  vec3 door(const Vehicle &c, int i) const;
  void crewOut(Vehicle &c);











  static Life::Npc *whoever(const Engine::Man &m);




  // He is of the crew no longer: somebody of the street, on his feet or on the ground, whom street_life.h looks after.
  static void leave(Engine::Man &m);







  void crewIn();





  // Who has been knocked down gets up by himself and comes back; until then the others leave the fire alone, one bends over him. True: that is what they are at.
  bool tend(Vehicle &c, float dt);




































  static const Lines L_DOWN;
  void over();







  bool hidden(vec3 p) const;  // he stares down the only street: then small and far off
  // A free place on its way, so many metres before the end, where he does not look.
  bool spot(float lo, float hi, float off, vec3 &g, vec3 &u) const;

















  bool aside(vec3 &g, vec3 &u);













  bool appear();










  void rolls(Vehicle &v, vec3 u);




  bool hop(Vehicle &v, float D);






  void engine(float dt);












































































































  vec3 post{0, 0, 0};  // where the man with the nozzle stands
  void work(Vehicle &c, Blaze *b, float dt);


























































  void clear();





  void step(float dt);









  // ---- pictures: the hose on the ground, the nozzle, a window that burns, a dumpster ----
  void hoseLine(MB &b, const VehS &o, const View &v) const;

































  void draw(MB &b, const Snap &s, const View &v) const;

















};
extern  const char *const L_DOWN_v[4] ;

extern  Fires fires;


