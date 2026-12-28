#pragma once
// ============================================================================
//  BASKETBALL, a part of 11i. SPORTS
//     One on one at any of the city's outdoor baskets, to eleven by ones and
//     twos. A shot is let go at the top of the jump. Whoever gets the ball
//     after the other one has had it takes it back past the arc first.
//     Everything is told from under the rim, x out into the court.
// ============================================================================

// Somebody on his feet: his steps are as long as the way he goes.
struct Runner {
  vec2 p, v;
  float yaw = 0, ph = 0, lean = 0, acc = 0, crouch = .25f, y = 0, vy = 0;  // y: off the ground
  int look = -1;
  bool foot = false;  // one comes down in this tick
  vec2 f() const;
  vec2 r() const;
  void go(vec2 want, float hold, float face, float dt);

















  BodyIn stand(const Look &L, vec3 o) const;
















};
vec3 onGround(const mat4 &X, vec2 q, float h = 0);




struct Hoops : Sport {
  static constexpr float RIM = Grounds::Court::RIM, RR = .2286f, BR = .12f, BOARD = -.375f, ARC = 6.0f, UP = .46f;  // UP: from the key to the top of the jump
  struct Man : Runner {
    float arms = 0, shot = -1, after = 9, reach = 9, slow = 0, cross = 9, skill = .5f, think = 0, late = 0;  // shot: seconds since he began to go up with it
    float side = 1, bounce = 0;                                                                              // hand he dribbles with, clock of the bounce 0..1
    vec2 to, seen;  // seen: where he thinks the other one is
    int jumped = -1;
    bool lay = false;
  };
  Man man[2];
  const Grounds::Court *court = nullptr;
  int end = 0;
  mat4 X;
  float half = 7, out = 12;  // half the width, how far out it goes
  vec3 b, bv, spin;          // the ball, y over the ground
  float turn = 0;
  int own = -1, last = 0, whose = -1;  // whose: only he may pick it up
  bool clear = false, flies = false, match = false, here = false, touched = false;
  int score[2] = {0, 0}, foe = 0, worth = 1, rolls = 0;
  float over_ = -1, looseT = 0, said = 0;
  Rng r{(uint32_t)time(nullptr) * 5u + 9};
  int sort() const override;
  const std::vector<Rival> *rivals() const override;
  const char *where() const override;
  bool season() const override;
  static const std::vector<Rival> &ladder();







  const char *name() const;
  vec3 world(vec2 q, float h = 0) const;
  static bool open();
  void take(const Grounds::Court &c, int k);




  void dress(Man &m, uint32_t seed, int fem, float skill);







  void idle(float dt) override;


































  void alone(float dt);










  // ---- the ball ----
  void give(int i);





  static float hop(float u);






  vec3 held(const Man &m) const;










  float scale(const Man &m) const;
  struct Knock {
    float board = 0, ring = 0, floor = 0;  // how hard it met them
    bool in = false;
  };
  static Knock through(vec3 &b, vec3 &bv, float h);






























  static bool drops(vec3 b, vec3 v);







  static bool toss(vec3 b, vec3 aim, float el, vec3 &v);







  void ball(float dt);












































  bool fell = false;  // through the ring, for the tests
  void swish();








  // Lets go of it. off: seconds from the top of the jump, below 0 too early.
  void loose(int i, float off, float cover);





























  // How much the other one is in the way of a shot.
  float cover(int i) const;







  void rise(int i, float dt);














  void tail(Man &m, float dt);










  // ---- the other one ----
  void brain(int i, float dt);

































































  int shots = 0;
  // A ball on its way to the floor and back belongs to nobody.
  void steal(int i);















  void apart();








  void put();



  void play(const Input &in, float dt) override;























































  float late = 0, lateT = 0;
  void gone();


  void leave() override;




  // ---- how they look ----
  Skel skel(int i, const Look &L) const;

















































  Skel body() const override;
  void frame(SportFrame &f) override;







  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override;










  void show() override;








  std::vector<KeyRow> keys() const override;



};
extern  Hoops hoops;
