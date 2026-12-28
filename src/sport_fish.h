#pragma once
// ============================================================================
//  FISHING, a part of 11i. SPORTS
//     From the bank of the Thames and of Fanshawe Lake. Throw it out, strike
//     when it really goes under, then give and take: a line that is too tight
//     breaks, one that is slack comes back empty. Against somebody it is the
//     biggest one in four minutes. Everything goes back into the water.
// ============================================================================

struct Fishing : Sport {
  struct Kind {
    const char *name;
    float lo, hi, pull;   // kilograms, how hard it fights
    int water;            // 1 river, 2 lake
    float day, dusk, night;  // how likely, by the hour
    unsigned back, side;
    float deep;           // height of the body as a share of its length
  };
  static const std::vector<Kind> &kinds();







  int sort() const override;
  const std::vector<Rival> *rivals() const override;
  const char *where() const override;
  bool season() const override;
  static const std::vector<Rival> &ladder();






  struct Bank {
    const char *name;
    float x, z, yaw;  // where one stands, and the way the water lies
    int water;
  };
  static const std::vector<Bank> &banks();  // sports_all.h
  static constexpr float LASTS = 240, ROD = 2.0f;
  enum { READY, BACK, FLIES, WAITS, FIGHT, HOLDS } st = READY;
  int spot = -1, foe = 0;
  bool match = false, here = false;
  float t = 0, left = 0, power = 0, over_ = -1;
  vec3 stand, lure, lv, tip;
  float yaw = 0, aim = 0;
  // the one on the hook
  int kind = -1;
  float kg = 0, dist = 0, side = 0, sway = 0, tired = 0, tight = 0, hot = 0, slack = 0, runT = 0, way = 1, biteT = 0, realT = 0, dipT = 9, reel = 0;
  bool real = false;
  float mine = 0, theirs = 0, theirT = 0;
  int mineK = -1, caught = 0;
  int look = -1;
  Rng r{(uint32_t)time(nullptr) * 9u + 2};

  static bool open();
  static bool wet(vec2 p);
  vec3 f() const;
  static vec3 other(const Bank &k);


  // where he stands, six metres along the bank
  void idle(float dt) override;








































  void put();
  float level() const;
  void choose();















  static float sq(float a);
  void bites();



  void lose(const char *why);



  void play(const Input &in, float dt) override;

































































































































  void gone();


  void leave() override;

  // ---- how it looks ----
  struct Way {
    vec3 d;  // the rod points there
    float bend = 0;
  };
  Way rod() const;










  float leaned = 0;
  Skel angler(vec3 p, float yaw_, const Look &l, const Way &w, bool holds, float crank, vec3 *a, vec3 *b) const;






















  Skel body() const override;



  vec3 theirFloat;
  void frame(SportFrame &g) override;




























  float size() const;



  static float thin(vec3 p, float);  // a line is seen by its glint, further than it is thick
  static void draw(MB &m, const SportMan &q, float d);







































  static void fish(MB &m, vec3 p, vec3 along, int kind);



























  vec3 eye, at;
  bool view(View &v, float, float, int mode, const Snap &s) override;












  bool close_ = false;
  float fov = 1;
  void show() override;




  std::vector<KeyRow> keys() const override;




};
extern  Fishing fishing;
