#pragma once
// ============================================================================
//  DISC GOLF, a part of 11i. SPORTS
//     The course in Rivers Edge, summer half of the year. The place is the real
//     one, where its holes run is not known, so these are laid by eye through
//     the trees that stand there. A disc is a wing that spins: it lifts, holds
//     its tilt, turns over when it is fast and falls off to the left at the end.
// ============================================================================

struct DiscGolf : Sport {
  struct Make {
    const char *name;
    float v, cl, cd, turn, fade;  // fastest throw, how it lifts and drags, how it rolls fast and slow
    unsigned col;
  };
  static const Make &make(int i);



  struct Flight {
    vec3 p, v, n{0, 1, 0};  // n: the way its top looks
    float spin = 0, t = 0;
    int kind = 0;
    bool down = false, in = false, hitTree = false, lost = false;
  };
  int sort() const override;
  const std::vector<Rival> *rivals() const override;
  const char *where() const override;
  bool season() const override;
  static const std::vector<Rival> &ladder();






  const std::vector<Grounds::Hole> &holes() const;
  static bool open();
  // ---- how it flies ----
  static vec3 wind();



  static void air(Flight &f, float dt);











  static Flight thrown(vec3 from, float yaw, float power, float tilt, float nose, int kind);










  static constexpr float POLE = 1.42f, TRAY = .78f, CHAIN = .28f;
  vec3 basket(int h) const;
  // One tick through the world. Returns false once it lies.
  bool move(Flight &f, float dt, int h, bool sounds) const;















































  static float gust(float a);

  enum { STANDS, DRAWS, THROWS, FLIES, WALKS } st = STANDS;
  bool match = false, here = false;
  int foe = 0, hole = 0, turn = 0, look = -1;  // turn: 0 his, 1 the other one's
  int strokes[2] = {0, 0}, here_[2] = {0, 0};  // the round, this hole
  bool done[2] = {false, false};
  vec3 lie[2];
  float yaw[2] = {0, 0}, t = 0, power = 0, tilt = 0, nose = .06f, over_ = -1, release = 0;
  int kind = 0, kindOf = 0;
  Flight fly;
  Rng r{(uint32_t)time(nullptr) * 15u + 4};
  // the other one tries a few throws in his head
  int tries = 0;
  float bestD = 0;
  float bestP[4] = {};
  int bestK = 0;

  static vec3 hand(vec3 at, float yaw);



  float toPin(int i) const;
  void face(int i);



  void tee();









  void next();

















  static float par(float d);
  void idle(float) override;































  void put();
  void let(int i, float p, float tl, float ns, int k, float swerve);





  float tt = 0;
  void lands();






























  vec3 next_;
  void rival(float dt);



















  static constexpr float PULL = .30f;  // from the turn of the shoulders to when it leaves the hand
  void play(const Input &in, float dt) override;





















































  void gone();


  void leave() override;

  // ---- how it looks: side on, the disc drawn back across the chest, then pulled through on a level line ----
  Skel thrower(int i, const Look &l, vec3 *disc, vec3 *n) const;


































  Skel body() const override;
  void frame(SportFrame &f) override;














  static void disc(MB &m, vec3 p, vec3 up, int k);







  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override;



















  void show() override;












  std::vector<KeyRow> keys() const override;



};
extern  DiscGolf discGolf;
