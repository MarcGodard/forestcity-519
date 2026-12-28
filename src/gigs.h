#pragma once
// ============================================================================
//  11f. GIGS
//     Two apps on his phone for whoever has wheels and an hour: CANOE brings
//     people where they want to go, CHIPMUNK brings them their supper. T takes
//     the phone out, E says yes, T says no. Offers come out of the city pack:
//     real doors of shops and houses, big places by name. Only a trip he has
//     accepted is a job (Missions::GIG); waiting for the next one is not, so
//     that the rest of the town goes on meanwhile. Nothing here goes over the
//     network. City packs only.
// ============================================================================

       void tradeTake(int k);  // trades.h: he takes the k-th job of the page
       std::vector<std::string> busPhone(int what);  // bus_page.h: 0 stops near him, 1 opens the map, 2 the trip he is on, 3 ends it
       bool storyPhone(int what);  // stories.h: 0 whether there are any, 1 opens their page, 2 leaves the chapter he is in
struct Gigs {
  enum { OFF, DRIVER, COURIER };
  enum { HOUSE, FOOD, BAR, CAFE, SHOP, CORNER, CAMPUS, HOSPITAL, STATION, AIRPORT, ARENA, KINDS };
  struct Place {
    int kind = HOUSE, lane = -1;
    vec3 p, road, dir, out;  // p: before the door. road, dir: the lane that passes it. out: from the door
    std::string name;
    char sells = 0;
  };
  struct Order {
    Place from, to;
    std::string who, what;
    uint32_t seed = 0;  // who comes to the door or to the kerb
    long pay = 0;
    float way = 0, heat = 1, shape = 1, frail = 1;  // metres; how hot and how whole the goods are; what a knock does to them
    bool hot = false, food = false, done = false;
  };

  // ---- kept in the save ----
  static constexpr float FIRST = 4.7f;
  float rating = FIRST;
  int rides = 0, drops = 0;
  long earned = 0;

  int as = OFF;            // what he is online as
  std::vector<Order> job;  // the trip: one ride, or one or two orders out of the same shop
  std::vector<Order> offer;
  float offerT = 0, nextT = 0, near_ = 0;  // near_: metres to the first stop
  static constexpr float THINK = 16;       // seconds to accept
  bool asks = false;                       // E is for the order just now, and he is told so
  bool aboard = false, errand = false;     // aboard: a passenger, or the goods. errand: he stands at a door where E is for the job
  Missions::Slot ride, last, hpOf;         // the car the passenger sits in; what he drove last; whose health hp is
  float clock = 0, out = 0, bye = 0, waitT = 0;
  float stars = 5, soft = 0, sayT = 0, knockT = 0, rodeT = 99, fastT = 0, limitT = 0, hp = 1;
  bool chased = false;
  vec3 was, wasP;
  Rng r{(uint32_t)time(nullptr) * 17u + 5};

  void reset(float rate, int rides_, int drops_, long sum);




  void stop();






  // The trip he is on, while he plays his game online: see Game::Stand. The cars get new places in the list.
  struct Held {
    int as;
    std::vector<Order> job;
    bool on, aboard, chased, down;
    Missions::Slot ride, last, hpOf;
    float clock, out, waitT, stars, soft, hp, whole, nextT;
  };
  Held hold() const;
  template <class F>
  void resume(const Held &h, F &&moved) {
    as = h.as, nextT = h.nextT, last = moved(h.last);
    if (!h.on) return;
    missions.sideBegin(Missions::GIG);
    job = h.job;
    aboard = h.aboard, chased = h.chased, down = h.down, ride = moved(h.ride), hpOf = moved(h.hpOf);
    clock = h.clock, out = h.out, waitT = h.waitT, stars = h.stars, soft = h.soft, whole = h.whole;
    was = flat(hero.v), wasP = hero.p, hp = h.hp;
    if (aboard && as == DRIVER && ride.i >= 0) fareIn(ride.gen, castLook(C_FARE, job[0].seed), cars.v[ride.i].kind == VK_MINIVAN);
  }

  // ---- who may ----
  static bool fits(int as_, const Vehicle &c);




  // What he goes with: the one he sits in, or the one he has just left standing round the corner.
  const Vehicle *wheels() const;





  const char *bar(int as_) const;





  enum { LEGS, PEDALS, MOTOR };
  int means() const;




  // ---- the hour ----
  static int part();



  struct Rush {
    float x;
    const char *why;
  };
  static Rush rush(int as_);




















  // ---- finding work: one small piece a tick, tiles far off have to be unpacked and ways found ----
  struct Named {
    int kind;
    float x, z;
    const char *name;
  };
  static const std::vector<Named> &named();








  static bool kerbside(Place &q, float reach);









  // Its back to the street and a fence between: he could climb it, but nobody has his supper brought that way.
  static bool fenced(const Place &q);













  static const char *wares(int kind);
  bool pick(int kind, vec3 c, float r0, float r1, Place &o, bool goods = false);




































  int deal(const float (&w)[KINDS]);







  struct Find {
    int step = 0, tries = 0, kind = -1;
    Order o;
    float near_ = 0;
  } find;
  std::future<vec2> job_;  // the ways of what is being looked for
  static float length(const std::vector<vec3> &w);




  float eta(float way) const;
  bool seek();













































  void second();










  // What it pays: the minutes it takes by what he goes with, the way there and the stops included, at a little under what a minute of a taxi shift earns. Rush hours, snow,
  // stars and tips bring it past that. Money is meant to come easily; a real fare in Ontario would be a tenth of it.
  static constexpr float MINUTE = 50;
  void price(Order &o, float fetch, float stops);







  void goods(Order &o);




























  // ---- the phone ----
  struct Row {
    int does;
    std::string s;
    const char *no;
  };
  enum { GO_DRIVE, GO_BRING, GO_OFF, AWAY, DROP, BOOK, BUSES, BUSMAP, BUSEND, TALES, TALEEND, TRADE = 100 };  // TRADE and on: a page of trades.h, from + 30 in the middle of a job
  static bool book(std::string &s);  // friends.h: the contacts, when he plays with others. True: something new
  static void bookOpen();
  std::vector<Row> row;  // the page that is open, empty: none
  std::string title;     // of a page that is not his own
  size_t at = 0;
  float pageT = 0, cardA = 0, tipT = 0;
  bool yes = false, no = false;
  static const char *app(int as_);
  bool phone() const;
  static bool sitting();  // at a table, in bed or at a game the keys mean something else
  // Before the shops, beds and churches: while the phone asks, or at the door of an order, the keys are for that.
  void listen();














  void open(bool trip);



















  void page(float dt);

































  // Every tick while no job is running.
  void idle(float dt);

























  static void quiet();



  void rest();
  void accept();











  void track(float dt);




  // ---- how he drives ----
  void feelStart();
  // Bit 1: a knock, and in `hard` how bad. Bit 2: hard on the brakes or round a bend. Bit 4: too fast for the sign.
  int feel(float dt, float &hard, float most = 7.6f);





























  bool down = false;

  // ---- on a trip ----
  void trip(float dt);












  void end();






  void rate(float s);




  const Order &now_() const;  // the one he is busy with
  void giveUp();











  // Out of a job without losing whoever is just walking off.
  void finish();




  // Knocked out or arrested: Missions::step() asks for this in place of its own words.
  void over(bool dead);







  void paid(const Order &o, float s, const std::string &word);









  static vec3 stand(const Place &q);



















  static float speed();
  void step_out(const Order &o);











  void say(const Order &o, const std::string &s);

  void drive(float dt);






































































































  static float worst(const Order &o);
  bool atDoor(vec3 p) const;
  // Leads to the street before a door first, and from close by to the door itself.
  void lead(const Place &q, const std::string &what);




  void bring(float dt);






















































































  float whole = 60;

  // ---- on the screen ----
  static unsigned colour(int as_);
  static std::string dist(float m);
  void draw(bool help);











































































};
extern  Gigs gigs;



