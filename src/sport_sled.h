#pragma once
// ============================================================================
//  TOBOGGANING, a part of 11i. SPORTS
//     Down the hill of Grounds::hill() against somebody on the track beside
//     his, best of three. Lying back is fast and steers badly, a sled that
//     does not point where it goes is slow, and in the middle stands a jump.
// ============================================================================

struct Sled : Sport {
  struct Man {
    vec3 p, v;
    float yaw = 0, steer = 0, tuck = 0, drag = 0, roll = 0, air = 0, done = -1, spin = 0, bob = 0, pushT = 0;
    vec3 up{0, 1, 0}, mark;  // mark: up to where his track is drawn
    float markYaw = 0;
    bool marks = false, fresh = false, fly = false;
    int look = -1;
  };
  Man man[2];
  Rng r{(uint32_t)time(nullptr) * 11u + 3};
  enum { WAITS, COUNT, RUNS, ENDS } st = WAITS;
  bool on = false, there = false;
  float t = 0, lane = 0, bump = 0;
  int foe = 0, wins[2] = {0, 0}, day = -1;
  int sort() const override;
  const std::vector<Rival> *rivals() const override;
  const char *where() const override;
  bool season() const override;
  static const std::vector<Rival> &ladder();






  static const Grounds::Hill &hill();
  static float land(vec3 p, vec3 *n = nullptr);












  void set(int i, float s, float w);








  static bool snowy();
  void gather();








  void idle(float dt) override;


















  void line();






  void put();

  // ---- what is left in the snow ----
  // How often a sled has pressed the snow here, 0..1: a used track is quicker. It goes with the marks, by the same clock.
  static constexpr int PS = 50, PW = 40;  // cells of 2 m down the hill, half a metre across
  struct Press {
    float k = 0, at = 0;
    float now() const;
    void add(float d);
  } press[PS][PW];
  static vec2 cell(vec3 p);



  float pressed(vec3 p) const;



  static vec3 lies(vec3 p);
  static void lay(vec3 a, vec3 b, float w, float k, int surf, int form, int cap);












  static void groove(vec3 a, vec3 b, float side, float w, float k, int surf, int form = 0, int cap = 0);



  void track(Man &m, bool end = false);


























  void mess(vec3 p, float size);






  // On foot back to the top, the sled on its rope behind: a line of steps beside the runs.
  void climb(int i);
















  void slide(Man &m, float dt, bool him, float wax);



  void move(Man &m, float dt, bool him, float wax);


































































  void tumble(Man &m, bool him);




  void rival(float dt);









  void play(const Input &in, float dt) override;




















































  int pushes = 0;
  float hissT = 0;
  void hiss(float dt, float v);




  void out();



  void leave() override;





  static constexpr float SEAT = .10f;
  static Skel skel(const Man &m, const Look &L);

































  Skel body() const override;
  void frame(SportFrame &f) override;
















  static void draw(MB &m, const SportMan &q, float d);






























  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override;












  void show() override;





  std::vector<KeyRow> keys() const override;
};
extern  Sled sled;
