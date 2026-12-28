#pragma once
// ============================================================================
//  11i. THE WESTERN FAIR
//     In its ten days of September: a midway with a wheel to ride, three games
//     of skill, things to eat, a couple of dozen grown-ups, and lamps after
//     dark. Where everything stands and when: kit_fair.inc. The wheel goes by
//     the clock of the world; everything else is his own, so among others each
//     plays at the same stalls without seeing the others play.
// ============================================================================
struct Fair {
  static constexpr int CABS = 12, WHEEL = 9;  // WHEEL: gRail.on while he rides it, beside the ways of rails.h
  static constexpr float TURN = 48;           // seconds for one round
  static constexpr long FEE = 5;
  float base = 0;  // height of the lot
  int cab = 0;
  float rode = 0;
  bool out = false;  // he has asked to be let off

  static mat4 at(vec2 q, float yaw);
  static vec3 stand(int i, float d);





  vec3 axle() const;



  vec3 across() const;
  static float angle(int k, float t);
  vec3 cabin(int k, float t) const;

  // ---- the games. One at a time, his keys are for that ----
  int game = -1, shots = 0, hits = 0, best = 0;
  float gt = 0, fly = -1, aimX = 0, aimY = 0, vx = 0, vy = 0, puck = 0, puckV = 0, needle = 0, over = 0;
  vec2 to;            // where the thing in the air goes, on the wall of the stall
  uint32_t down = 0;  // bottles or ducks that are
  bool won[3] = {};   // this evening's prizes: each only once in a game day, then it is for fun
  int wonDay = -1;
  static constexpr float WALL = -1.05f;  // where bottles and ducks stand, along x of the stall

  static vec2 bottle(int k);  // z, height
  vec2 duck(int k) const;




  void play(int i);





  void stop();
  bool keys(const Input &in);










  vec2 sway() const;



  float power() const;  // faster with every swing
  void shoot();











  void land();























  void done();























  void games(float dt);

















  // ---- every tick ----
  float tune = 0;
  int note = 0;
  void step(float dt);







































  void stall(int i);



















  void ride(float dt);














  void off();






  void organ(float dt);







  // ---- how it looks ----
  enum { M_RIM, M_BULBS, M_FEET, M_CAB, M_TENT, M_GATE, M_POLE, M_TOWER, M_N };
  GpuMesh mesh[M_N];
  GpuMesh tent[Kit::FS_N];
  bool made = false;
  static void bulbs(MB &m, vec3 a, vec3 b, int n, const unsigned *c, int nc, float r = .06f);


  void make();




















































































































  // Everybody there is grown up. They walk up and down, stop and look; the same every evening, from the clock alone.
  void folk(MB &b, const Snap &s, const View &v) const;










































  void draw(MB &b, const Snap &s, const View &v);













































  // What moves in the stalls: bottles, ducks, the weight of the striker, balls in the air.
  void toys(MB &b, const Snap &s) const;














































  void show() const;








  void film(View &v) const;






  Skel skel() const;





  bool view(View &v, float yaw_, float pitch, int mode, const Snap &s) const;






};
extern  Fair fair;
Skel rideSkel();
bool rideView(View &v, float yaw, float pitch, int mode, const Snap &s);


void rideKeys(const Input &in);


