#pragma once
// ============================================================================
//  SKATING AND SHINNY, a part of 11i. SPORTS
//     Blades run along and hold across: he turns by leaning on an edge, pushes
//     off sideways and stops by standing across. Shinny is three a side to
//     five, two boots for a goal, nobody in it, and the puck stays down.
//     All of it is worked out in the frame of the rink, x from goal to goal.
// ============================================================================

struct Skating : Sport {
  static constexpr float SK = .062f;  // sole over the ice
  struct Man {
    vec2 p, v;
    float yaw = 0, lean = 0, ph = 0, push = 0, stopT = 0, side = 1, brake = 0, low = 0;
    // the stick: pulled back 0..1, seconds since he let go, since he reached out, clock of the hands
    float wind = 0, hit = 9, poke = 9, hands = 0, rest = 0, think = 0, late = 0;
    vec3 heel{.95f, 0, .3f};  // of the stick, in his own frame: ahead, up, right
    vec2 want, plan;
    float hard = 0, skill = .5f;
    int look = -1;
    vec3 from;  // of the scrape he is making
    bool scrape = false;
    vec2 f() const;
    vec2 r() const;
    vec2 blade() const;  // middle of it
    float speed() const;
  };
  static constexpr int MEN = 6;
  Man man[MEN];
  const Grounds::Rink *rink = nullptr;
  int here = 0;         // how many are on the ice
  bool sticks = false;  // shinny, else they only skate
  Rng r{(uint32_t)time(nullptr) * 13u + 7};

  // ---- one body on two blades ----
  void glide(Man &m, float dt, bool him);







































































  static constexpr int CUTS = 1800;
  struct Cut {
    vec3 p, d;
    float t = -1e9f, fill = 0;
  };
  std::vector<Cut> cuts = std::vector<Cut>(CUTS);
  long cut = 0;
  float cutT = 0;

  void apart();












  // ---- how he looks: worked out where he stands, then carried into the world ----
  vec3 world(vec2 q, float y = 0) const;
  vec3 turned(vec2 q) const;
  static BodyIn stance(const Man &m, const Look &L);





































  // Free arms swing across against the legs.
  static void swing(BodyIn &b, const Man &m);







  static constexpr float SHAFT = 1.30f;  // from the upper hand to the heel
  // Both hands on the stick, the blade on the ice as near as they reach to where it is wanted.
  static vec3 holdStick(BodyIn &b, const Man &m);

































  Skel skel(const Man &m, const Look &L, bool stick, vec3 *a = nullptr, vec3 *b = nullptr, vec3 *n = nullptr) const;

















  // ---- the puck ----
  static constexpr float PR = .014f, DRAG = .45f;
  vec3 pk, pv;
  int own = -1, last = -1, meant = -1;  // whose it is; who had it; whom it is passed to
  float loose = 0;
  static constexpr float MOUTH = .62f, BOOT = .13f;
  float line() const;  // x of the goals
  int score[2] = {0, 0};
  static int side(int i);  // 0 goes towards +x
  static float way(int i);
  float puckT = 0, calmT = 0;
  bool match = false;
  int kick = 0;  // whose puck it is after a goal
  void lose(int i, vec2 v);




  void puck(float dt);




































































  void over();




  std::string said;
  float saidT = 0;
  virtual void shout(const char *s);
  void restart(int k);



  void goal(int k);







  float goalT = 9;

  // ---- what the others do ----
  vec2 goalOf(int s) const;  // where side s wants it
  float open(int i, vec2 to) const;









  void shoot(int i, vec2 to, float v, float up = 0);







  void pass(int i, int k);









  void mind(int i, float dt);





































































  // Straight at a puck that lies free, so that the blade comes over it and not he.
  void after(Man &m, vec2 q) const;





  static vec2 lerp2(vec2 a, vec2 b, float t);
  // Reached for somebody else's puck: whether it comes loose is a matter of where his blade is.
  void pokes(float dt);













  void hands(float dt);














  // ---- the people ----
  float dressed = -1;
  void gather(const Grounds::Rink &k, int n, bool game, uint32_t seed, float skill);





























  // Round and round, as everybody does.
  void round(int i, float dt);










  void run(float dt);







  bool on = false;  // he is on the ice, man 0

  static bool hours(bool game);
  bool standsAt(const Grounds::Rink &k) const;



  void about(float dt, const Grounds::Rink &k, bool game, int n, float skill);





  static bool close(const Grounds::Rink &k);

  void onIce(Sport *s, vec2 at);








  void put();



  void leave() override;





  Skel body() const override;
  void frame(SportFrame &f) override;











  void scratches(MB &m, const View &v) const;










  float eyeX = 0, eyeZ = 0;
};

struct FreeSkate : Skating {  // by the bandshell, for nothing but the pleasure, and against the clock
  float lap = 0, seen = -1;
  int part = 0;  // of the lap: quarters done
  bool runs = false;
  void idle(float dt) override;
















  void play(const Input &in, float dt) override;














  int first = 0, way = 0;  // way: the way round of this lap: 1 or 3 quarters on
  void laps(float dt);



























  bool view(View &, float, float, int, const Snap &) override;  // the one behind his back will do
  void show() override;


  std::vector<KeyRow> keys() const override;
};

struct Shinny : Skating {
  static constexpr int TO = 5;
  int sort() const override;
  const std::vector<Rival> *rivals() const override;
  const char *where() const override;
  bool season() const override;
  static const std::vector<Rival> &ladder();







  int foe = 0;
  float cam_ = 0, over_ = -1;
  vec3 eye, at;
  void idle(float dt) override;





















  void play(const Input &in, float dt) override;

























































  float calls = 0;
  void out();


  void shout(const char *s) override;


  bool view(View &v, float, float, int mode, const Snap &s) override;















  void show() override;



  std::vector<KeyRow> keys() const override;



  void boots(MB &m, const View &v) const;
















};
extern  FreeSkate freeSkate;
extern  Shinny shinny;
