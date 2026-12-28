#pragma once
// ============================================================================
//  20c. LOOKING UP THE BUS
//     On the big map (M) the key T turns the buses on: every route in its
//     colour, their stops with number and name, when the next ones come, a
//     route by itself, and the way from here to any place on foot and by bus.
//     The plan is kept: a pin leads to the stop, on board the ride tells where
//     to get off. The phone (T) shows the stops close by and opens this.
// ============================================================================
struct BusPage {
  static constexpr float FOOT = 1.35f, ROUND = 1.28f;  // m/s on foot; how much longer a way is than the straight line
  bool on = false, wants = false;  // on: the map shows buses; wants: the phone asks for it
  int route = -1, stop = -1;       // what he has picked: one of transit.route, of transit.stop
  struct Leg {
    bool ride;
    int from, to;  // stops, -1: where he is, where he wants to go
    int trip = -1, date = 0, a = 0, b = 0;  // which stops of its way
    double dep, arr;
    vec2 p, q;
  };
  struct Plan {
    std::vector<Leg> leg;
    double dep = 0, arr = 0;
  };
  std::vector<Plan> plan;
  size_t at = 0;
  bool asked = false;  // a trip has been looked for
  vec2 goal{0, 0};
  std::string goalName;
  // the one he follows
  Plan go;
  size_t step = 0;
  bool follows = false;
  float nearest = 1e9f;  // how near he has been to where this leg begins or ends
  bool rode = false;     // on a bus until now
  int at_ = -1;
  float replanT = 0;

  // ---- how to get there ----
  struct Day {
    int date = -1;
    std::vector<std::vector<int>> trip;           // by way: those of that day, by departure
    std::vector<std::vector<std::vector<int>>> t;  // when each of them leaves its stops
  };
  Day day[2];
  Day &of(int date);
















  static float walk(vec2 a, vec2 b);
  // Earliest arrival with one ride, two, three (rounds after Delling, Pajor and Werneck): out of each round the way that is quicker than all before.
  std::vector<Plan> find(vec2 from, vec2 to, double now);

































































































  void seek(vec2 to, const std::string &name);













  static std::string line(const Leg &l);

  // ---- following it ----
  void take(const Plan &p);



  void stopIt();



  void tick(float dt);

















































  void again();











  std::string now_() const;







  // ---- on the map ----
  std::vector<std::vector<vec2>> shape;            // of each way
  std::vector<std::vector<int>> ways;              // of each route: those with trips, the commonest first
  std::vector<std::array<float, 4>> chip;          // the numbers at the left
  void build();




















  static unsigned ink_(int r);





  void poly(const Chart::Eye &e, const std::vector<vec2> &p, float w, vec4 c) const;






  std::vector<vec2> part(const Leg &l) const;






  int hover(const Chart::Eye &e, vec2 cur) const;









  int chipAt(vec2 c) const;




  // Under the names.
  void under(const Chart::Eye &e);
































  // Panels, over everything.
  void over(const Chart::Eye &e, vec2 cur);





































  void about(float x, float y, float w, int today);


























  double timesT = -1e18;
  int timesOf = -1;
  std::vector<Transit::Come> come;
  void times(float x, float y, float w);
















  std::vector<float> planY;
  void trips(float x, float y, float w, vec2 cur);






































  // The whole way between the panel and the legend.
  void frame() const;










  // One frame on the map with ENTER or a click. True: it was for the buses.
  bool press(const Chart::Eye &e, vec2 cur);























  void toggle();
  // For the phone: the stops around him, nearest first, each with its next bus.
  std::vector<std::string> close();











};
extern  BusPage busPage;
void busUnder(const Chart &c);
void busOver(const Chart &c);
bool busPress(const Chart &c);
bool busShown();
bool busCan();
void busToggle();
std::vector<std::string> busPhone(int what);




