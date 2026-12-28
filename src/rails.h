#pragma once
// ============================================================================
//  16e. RIDING TRAINS
//     As a passenger: a coach that stands at the station, a seat by the window,
//     out of town and a day somewhere else. Or on a freight car: he runs beside
//     it, grabs the ladder, climbs to the roof, walks from car to car, ducks
//     under bridges and jumps off before the city ends. Where the train is
//     follows from the clock alone (trains.h), so nothing waits for him.
//     The mode is PM_RIDE as on the bus; gRail in trains.h says it is a train.
// ============================================================================
struct Rails {
  enum { OFF, COACH, LADDER, ROOF };
  static constexpr float FLOOR = 1.30f, SEAT = FLOOR + .46f, PITCH = 1.67f;
  Trains::Train t;           // his train as it is now
  vec3 l;                    // where he is on the car: along it, above the rails, to its right
  float yaw = 0, ph = 0, sp = 0, hop = -1, since = 0, rode = 0, side = 1, ducked = 0, told = 0;
  float go = 0, across = 0;
  bool enter = false, jump = false, crouch = false;
  const char *to = "";
  int fare = 0;
  float watchT = 0;

  // ---- frames ----
  struct Axes {
    vec3 c, f, n;  // middle on the rails, along, to the right
    vec3 at(vec3 q) const;
    vec3 local(vec3 p) const;




  };
  static Axes axes(const Trains::Train &t, int j);



  bool find();




  static const Trains::Entry &entry(const Trains::Train &t);



  static float roofOf(const Trains::Train &t, int j);





  // ---- on and off ----
  void start(int how, const Trains::Train &q, int j, vec3 at);







  void end();
  void off(vec3 out, float hard);















  // The harm of a jump: by how fast it goes and from how high. Who tucks in (X) and rolls gets away with half.
  float harm() const;

  // ---- every tick ----
  void keys(const Input &in);




  void step(float dt);


















  void lost();




  void still();




  // ---- as a passenger ----
  static constexpr float ST_X = 242, ST_Z = 290, PLATFORM = 12;
  static float seatX(int k);
  void platform();

























  // On the platform with no train in: to wait for the next one. The last thing in a tick to want E, so whatever else is there has it, see game.h.
  void ask();























  static int price(const char *to);
  void coach(float dt, bool f);



























  // The rest of the day is told, not shown. He comes back by the next train that suits.
  void away(bool soon);































  // ---- on a freight car ----
  void beside();






























  float room() const;




  bool low(float ahead) const;








  void freight(float dt, bool f, bool j);



































































  // ---- the railway watch ----
  void watch(float dt);


















  const Trains::Entry *last = nullptr;

  // ---- how it looks ----
  Skel skel() const;

























  bool view(View &v, float yaw_, float pitch, int mode, const Snap &s) const;





















  // Those who sit in the coach with him, always the same on the same train.
  void draw(MB &b, const Snap &s, const View &v);




























};
extern  Rails rails;
