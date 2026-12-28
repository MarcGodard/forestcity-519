#pragma once
// ============================================================================
//  17. THINGS TO FIND, PLACES TO GO
//      Pick-ups, lost tapes, stunt jumps, the spray shops, the surplus stall
//      and the safehouse, and the light that marks a spot in the street.
// ============================================================================

float len2(vec3 a);
mat4 mScale(float k);




bool near2(vec3 a, vec3 b, float r, float h = 3);
vec3 onLand(vec3 p);


  // p.y comes in as the highest ground to stand on

// ---- a column of light over a ring on the ground, and an arrow that can be seen from far away ----
struct Beacon {
  vec3 p;
  float r;
  vec3 col;
  bool arrow;
};
struct Beacons {
  static constexpr float TAG = 777;
  std::vector<Beacon> list;
  void add(vec3 p, float r, unsigned col, bool arrow = true);  // emptied before every tick
  // The light itself is additive, so it goes through the particles: put in for one frame, taken out at the start of the next.
  void clear() const;



  void draw(MB &b, const View &v, float t) const;








































};
extern  Beacons beacons;

// ---- painted signs of our own ----
extern  vec4 tSpraySign, tSurplus, tTapeLabel, tWanted, tLottSign, tMotors;
void paintPlaces();













































// ---- what lies about ----
enum PickKind { PU_TAPE, PU_FOOD, PU_ARMOR, PU_BAT, PU_PISTOL, PU_SMG, PU_BRIBE, PU_CASH, PU_N };
extern  const unsigned PICK_COL[PU_N] ;
struct Pick {
  int kind;
  vec3 p;
  long price;
};  // price 0: free, comes back after a while. p.y: highest ground
// ---- where everything is ----
// y is always the highest ground a thing may stand on: it is put down on whatever lies below that. `placescheck` walks to every one of these.
extern  Pick PICKS[31] ;
static const int PICK_N = sizeof PICKS / sizeof *PICKS;

struct Booth {
  const char *name;
  vec3 p;
  float yaw;
};  // yaw: the way its front looks
extern  Booth SPRAY[3] ;
static const int SPRAY_N = 3;
extern  Booth STALL[1] ;
extern  Booth SAFE, WANTED, MOTORS;

// Sixty tapes of the skate video Mina shot all summer.
extern  vec3 TAPES[60] ;
static const int TAPE_N = sizeof TAPES / sizeof *TAPES;

// Plywood ramps somebody left where the ground ends, all of one size: p on the ground under the middle, yaw the way up.
extern  const vec3 RAMP_SIZE;  // half length, height at the lip, half width
extern  struct Plywood {
  vec3 p;
  float yaw;
} RAMPS[8] ;

// Unique jumps: take-off within r of p while heading along yaw; d: metres to fly. wet: coming down in the river counts.
struct Jump {
  const char *name;
  vec3 p;
  float r, yaw, d;
  bool wet;
};
extern  Jump JUMPS[20] ;
static const int JUMP_N = sizeof JUMPS / sizeof *JUMPS;

struct Places {
  GpuMesh mesh[PU_N], booth, door, stall, board, easel, ramp;
  float back[PICK_N] = {};
  bool tape[TAPE_N] = {};
  int tapes = 0;
  bool jump[JUMP_N] = {};
  int jumps = 0;
  float clock = 0;
  struct Coin {
    vec3 p, v;
    long amt;
    float t;
  };
  std::vector<Coin> coins;
  Rng r{1977};
  // the spray shop at work, and the dip to black that hides what must not be seen
  int spray = -1;
  float sprayT = 0;
  uint32_t sprayed = 0;
  bool freebie = false;
  float dipT = -1;
  std::function<void()> dipDo;
  long spent = 0, earned = 0;
  int hues = 0;
  int rented = 1;  // the place he sleeps at. 1: the flat he began with, 2: another he rents, 0: his own
  // the jump he is in the middle of
  int fly = -1;
  float airT = 0, landT = -1;
  vec3 from, camAt;
  bool camOn = false;
  float flyD = 0, flyTop = 0;
  long fly0 = 0;
  bool wasUp = false;
  int flyVeh = -1;
  // breaking things for money
  float rageT = 0;
  int rage = 0;
  long rageSum = 0;

  static void solid(vec3 c, vec3 h, float yaw, bool ramp = false);














  void init();
















  void makePicks();









































































  // Sheets of plywood on scaffold tubes; the skirt goes on into the ground, which is not level everywhere.
  void makeRamp();









































  void makeBooth();




















































  void makeStall();




































  // ---- money, and what it says about it ----
  void pay(long d, const char *why = nullptr);






  bool spend(long d);










  void dip(std::function<void()> f);





  float dark() const;
  bool busy() const;  // nobody drives just now

  static void mend(Vehicle &c);













  void sprayStep(float dt);
















































































  float shutter() const;

  // ---- everything that is walked into ----
  void take(int kind);




























  static const char *label(int kind);



  bool full(int kind) const;
  void step(float dt);



























































































































  // A few quarters in parking meters and pay phones, and a bonus for wrecks in a row.
  void breakage(float dt);

































  // ---- the unique jumps ----
  static bool airborne();







  void flying(float dt);




































































  void land();























  // ---- the picture ----
  void draw(MB &b, const Snap &s, const View &v);






















































  // The television camera beside a unique jump.
  void film(View &v) const;









  static vec3 game_at();
};
extern  Places places;
