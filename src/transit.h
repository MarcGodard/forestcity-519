#pragma once
// ============================================================================
//  4d. THE BUSES' TIMETABLE
//     Every route, branch, stop and trip of the city's transit agency, out of
//     cities/<name>.bus (tools/city_transit.py makes it from the open schedule).
//     Where a bus is follows from the clock alone, so everybody in a shared
//     world sees the same ones. Buses on the road: buses.h. Riding: riding.h.
//     Looking it up: bus_page.h.
// ============================================================================
struct Transit {
  static constexpr int DAY = 86400;
  struct Stop {
    int code;     // the number on its sign, 0 none
    vec2 p, at;   // where the agency has it; where the bus stands, and
    float yaw;    // how it is headed there
    std::string name;
    std::vector<std::pair<int, int>> by;  // ways that serve it, and as which of their stops
    std::vector<int> routes;
  };
  struct Route {
    std::string no;
    uint32_t ink;
  };
  struct Yard {  // a lane of a plaza or campus, which the pack has as asphalt only. from, to: metres along the half before and after it, below 0 none
    float from, to;
    std::vector<vec2> p;
    std::vector<float> d;
  };
  struct Way {  // items: halves of roads (road * 2, + 1 against its points), below 0 yard -1 - i
    int route = 0;
    std::string no, to;  // over the windshield: 2A, ARGYLE MALL VIA HALE & TRAFALGAR
    float a = 0, b = 0;  // where on the first item it begins, on the last it ends
    std::vector<int> item;
    struct At {
      int stop;
      float m;  // metres from its start
      bool time, on, off, skip;  // a time point; people get on, off; the bus does not come by
      mutable int pole = -1;     // of townStops()
    };
    std::vector<At> stop;
    std::vector<int> trip;  // by departure
    float len = 0;
    std::vector<float> base, enter;  // metres from its start to where each item begins, and to where the bus comes onto it: a yard joins a half on the way
    std::string sign() const;
  };
  struct Trip {
    int way, t0, prof, mask, next, lead;  // t0: s after midnight. next: the trip this bus goes on with, lead: the way there; -1 none
  };
  bool on = false;
  std::vector<Stop> stop;
  std::vector<Route> route;
  std::vector<Yard> yard;
  std::vector<Way> way, lead;
  std::vector<std::vector<uint16_t>> prof;  // seconds from stop to stop and at the stop, in turn
  std::vector<Trip> trip;
  std::vector<int> before;  // the trip a bus comes from, -1 it comes out of the garage
  int first = 0;            // the day the schedule begins, in days since 1970
  std::vector<uint16_t> days;  // which services run on each of its days
  std::map<int, uint16_t> made;

  float roadLen(int id) const;





  void measure(Way &w);




















  bool open();








































































































  // ---- days ----
  // Which services run. Outside of the schedule the same kind of day: public holidays of Ontario as those in it (the others of them run as a Sunday), and from May to August
  // weekdays as those between the terms, when the trips for schools and colleges stay away.
  int services(int date) const;

























  int on_(int date);





  bool runs(int t, int date);
  static const char *kind(int date);



  // ---- the clock ----
  static double now();  // on the watch of the game, in seconds
  // When a trip is at its k-th stop, in seconds after midnight; leave: when it goes on from there.
  int when(int t, int k, bool leave = true) const;





  int end(int t) const;
  double first_(double now);





  // Metres along its way by the timetable, s seconds after midnight.
  float metres(int t, double s) const;













  // The place m metres along a way.
  vec2 place(const Way &w, float m, vec2 *dir = nullptr) const;






















  // ---- what comes next ----
  struct Come {
    int trip, date, k;
    double t;  // on the clock of now()
  };
  std::vector<Come> next(int s, double from, int most, double within = DAY);

















  static std::string clock(double t);
};
extern  Transit transit;
