#pragma once
// ============================================================================
//  TENNIS, a part of 11i. SPORTS
//     On the courts the pack knows, measured on aerial photos. A tie-break to
//     seven, two points ahead. The ball flies, dips and jumps by its spin; a
//     stroke is good when the racket meets it well before the body, and where
//     the keys point at that moment is where it goes. He is always at -x.
//     Under the domes at the university all year, from seven to eleven.
// ============================================================================

struct Tennis : Sport {
  static constexpr float L = 11.885f, W_ = 4.115f, BOX = 6.4f, BR = .033f, SWING = .17f;
  static float net(float z);
  struct Man : Runner {
    float swing = -1, meet = .17f, skill = .5f, late = 0, wait = 0, slow = 0;  // swing: seconds since it began, meet: when it is to meet the ball
    vec3 at;                                                                    // where, in the frame of the court
    float side = 1;                                                             // 1 forehand
    bool serve = false, hits = false;
    vec2 aim;
    vec3 head, face;  // the racket: middle of its strings, and where they look
  };
  Man man[2];
  mat4 X;
  int court = -1, foe = 0;
  bool match = false, here = false;
  vec3 b, bv;
  float spin = 0;  // turns forward, rad/s over 100
  enum { DEAD, TOSS, PLAY } st = DEAD;
  float t = 0, wait = 0, over_ = -1;
  int by = 0, bounces = 0, server = 0, faults = 0, score[2] = {0, 0}, rally = 0;
  bool fresh = false;  // a serve that has not come down yet
  Rng r{(uint32_t)time(nullptr) * 3u + 1};
  int sort() const override;
  const std::vector<Rival> *rivals() const override;
  const char *where() const override;
  bool season() const override;
  static const std::vector<Rival> &ladder();







  static bool privat(vec2 p);





  struct Court {
    vec2 p;
    float yaw;
    const Grounds::Dome *dome;
    float off;  // from the middle of the dome, along it
    float floor() const;
    bool open() const;
  };
  static const std::vector<Court> &courts();















  const Grounds::Dome *roof() const;
  void skin();
















  vec3 world(vec3 q) const;
  static bool open();

  // ---- the ball ----
  static void fly(vec3 &p, vec3 &v, float spin, float dt);





  static bool jump(vec3 &p, vec3 &v, float &spin);








  // The speed upwards that takes a ball from p, at v over the ground, down at a certain distance.
  static vec3 launch(vec3 p, vec2 to, float v, float spin);











  static float overNet(vec3 p, vec3 v, float spin);







  void strike(int i, vec2 to, float v, float sp);







  void point(int k, const char *why);













  int first = 0;
  void fault(const char *why);




  void ball(float dt);



































  // ---- strokes ----
  // When the ball will be before him, and where. Below 0: never.
  float comes(const Man &m, float dir, vec3 *at = nullptr, float most = .5f, float ahead = .42f) const;
















  void begin(int i, vec3 at, float in);





  void hit(int i);


























  void serveBall(int i, float e, float x);









  void moveSwing(int i, float dt);











  // ---- between the points ----
  vec2 place(int i) const;




  void ready(float dt);












  vec3 held(int i) const;



  void toss(int i, float dt);











  static constexpr float TOP = .60f;  // when a tossed ball hangs where a stretched arm meets it

  void rival(float dt);








































  void idle(float dt) override;

















































  void put();



  float err = 0, errT = 0;
  vec3 spot;
  void play(const Input &in, float dt) override;































































  void gone();


  void leave() override;




  // ---- how they look ----
  // The strings travel from behind him through the ball and over the other shoulder; the hand is where the handle ends.
  Skel skel(int i, const Look &l, vec3 *a = nullptr, vec3 *e = nullptr, vec3 *n = nullptr) const;


























































  static constexpr float GRIP = .50f;
  Skel body() const override;
  void frame(SportFrame &f) override;










  static void draw(MB &m, const SportMan &q, float d);





























  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override;













  void show() override;







  std::vector<KeyRow> keys() const override;



};
extern  Tennis tennis;
