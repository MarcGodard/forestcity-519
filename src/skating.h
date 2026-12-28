#pragma once
// ============================================================================
//  13. SKATING
//     120 Hz simulation. The skater is a point on the ground with a heading;
//     speed lives along the wheels, so ramps, carving and grinds all follow
//     from projecting gravity and velocity onto whatever is underneath.
// ============================================================================

static const float DT = 1.f / 120, GRAV = 11.2f, PUSH_MAX = 8.6f, SPIN_RATE = 7.6f, COMBO_T = 1.0f;
static const float STEP_UP = .16f, BUMP_UP = .26f, AIR_STEP = .24f,
                   SLAM = 6.0f;  // rolls over curbs, bumps up low pads, clips onto edges in the air, bails above this wall speed

struct Popup {
  std::string s;
  float t = 0, life = 1.6f;
  vec4 col;
  float size = 26;
};
struct FlipDef {
  Key k;
  const char *name;
  float roll, shove, pitch, dur;
  int pts;
};
extern  const FlipDef FLIPS[6] ;
struct Gap {
  const char *name;
  vec3 a0, a1, b0, b1;
  int pts;
};  // take off inside a, land inside b
extern  const Gap GAPS[23] ;

struct Combo {
  bool on = false;
  std::vector<std::string> names;
  float base = 0;
  int mult = 0;
  float timer = 0;
  int rail = -1;
};
struct TrickRec {
  bool valid = false, bail = false;
  long t0 = 0, t1 = 0;
  std::string title;
  long pts = 0;
  struct Ev {
    long t;
    int type;
  };
  std::vector<Ev> ev;
};  // ev: 0 pop 1 flip 2 grind 3 land 4 bail 5 grind end

enum SkState { SK_GROUND, SK_AIR, SK_GRIND, SK_BAIL };
struct Skater {
  float curbAt = -9, wallAt = -9;
  // Contact is asked about every tick: one knock when wheels or nose meet something, silence for as long as they stay against it.
  static void knock(float &last, float quiet, float vol);



  vec3 pos = startAt(), vel, up{0, 1, 0}, n{0, 1, 0};
  float yaw = 0;
  int stance = 1;
  SkState st = SK_GROUND;
  Rng r{99};
  float steer = 0, crouch = 0, pushT = -1, airT = 0, spin = 0, spinV = 0, visY = 0, landT = 9, landAmt = 0, tl = 1, bailT = 0, fade = 1, pitchV = 0, wet = 0,
        brakeT = 0, airTop = 0;
  bool charging = false, vert = false, boardRev = false, popped = false, align = false;
  vec3 takeoff;
  const FlipDef *flip = nullptr, *flipBuf = nullptr;
  float flipT = 0, flipDur = 0, flipBufT = 0, popBufT = 0;
  int flipN = 0, airTricks = 0, bare = 0;
  float grabT = 0;
  int grab = 0;
  bool grabScored = false;
  float grabW = 0;
  float catchT = 9;
  int rail = -1, lastRail = -1, gType = 0, wantMod = 0, vertQ = -1;
  float gs = 0, gv = 0, gdir = 1, bal = 0, balV = 0, gT = 0, gYaw = 0, noGrind = 0, vertU = 0, aimYaw = 0;
  vec3 snapO, press;
  bool manual = false, manDead = false, manNew = true, manW = false, manS = false;
  float mBal = 0, mBalV = 0, mT = 0, tired = 0;  // tired: balance seconds already spent in this combo
  int tow = -1, towCan = -1, towN = 0;
  uint32_t towGen = 0;
  float towT = 0, towU = 0, towV = 0, towA = 0, towD = 0, towYaw = 0, towBuf = 0, towOff = 9;
  vec3 towP;  // tow: the car held on to by its rear bumper, towCan: the one within reach. U, V: how far to the side and how fast, A: arm stretched out, D:
              // metres pulled, N: milestones passed, P: the hand
  int over = -1, hops = 0;  // the kind of vehicle this jump has passed above; how often it has bounced off bodywork
  struct Safe {
    vec3 p;
    float yaw;
  };
  std::vector<Safe> trail;
  float safeT = 0, resetT = 9;  // recent spots on open ground, newest last
  Combo cb;
  long score = 0, best = 0, shown = 0;
  std::vector<Popup> pops;
  std::string banner;
  float bannerT = 9;
  int bannerKind = 0;
  std::vector<std::string> recent, spots;
  TrickRec rec, last;
  long tick = 0;
  float lastBankT = 99, idle = 0;
  float shake = 0;
  Pose pose = restPose();
  quat qv, bq;
  vec3 bpos;
  Skel sk;
  vec3 body{0, 1, 0}, look{1, 0, 0};
  vec3 rp[J_N], rq[J_N];
  struct {
    vec3 p, v, w;
    quat q;
  } loose;

  // ---- scoring ----
  void popup(const std::string &s, vec4 c, float size = 26, float life = 1.5f);



  void event(int type);


  void beginRec();






  std::string comboTitle() const;





  // The same trick again within the last few is worth less each time, and its third showing in a combo adds no multiplier.
  void trick(const std::string &name, float pts, bool fresh = true);
















  void bank();






















  void saveRec(bool bail, const char *why = "Ollie");









  // ---- helpers ----
  float boardYaw() const;
  vec3 fwd() const;
  static float yawOn(vec3 t, vec3 nn);


  // the heading whose projection on the plane nn runs along t
  void fakie();



  void setY(float y);


  // move the physics point, let the picture catch up
  static int quarterAt(vec3 p);











  // Push p out of walls. Overlap that this tick's motion did not cause (a riser just dropped off) eases out instead of jumping.
  bool walls(vec3 &p, float rad, float step, float h, vec3 &wn, int ignore) const;








  static int deckOf(int q);

  // a quarter pipe's platform is the next solid; it must not act as a wall while riding up
  void toAir(bool pop);

























  void pop(float c);























  // Leaving a quarter pipe upwards: stay over the transition and come back down on it.
  bool launchVert(vec3 nn, int si);
















  void vertPath(bool toDeck);













  void startFlip(const FlipDef &f);







  void flipKey(const FlipDef &f);
















  void endFlip();










  // ---- bail ----
  void bail(const char *why);




































  // Somebody in the way, `to` from here: a shoulder at an angle costs speed, only a head-on hit at speed puts him on the ground.
  void bump(vec3 to);






















  bool inWater(vec3 p) const;
  void ragdoll();















































































































  // The dropped board is a small rigid body: wheels, nose, tail and deck corners are its contact points.
  void tumbleBoard();





















































































  void respawn(vec3 p, float y);




































  // The sidewalk nearest to p: where R puts someone who is stuck. False if there is no street within 90 m.
  static bool sidewalk(vec3 &p, float &y);


































  void respawnNear();


















  // ---- grinding ----
  // An edge can take the board from further away on the outside than from its own top surface.
  static float reach(const Rail &q, vec3 off, vec3 d, float out);
  bool edgeOk(int i, float y) const;

  // rolling off a ledge must not catch that ledge
  // If this jump is clearly aimed at an edge, bend the flight gently so the board comes down on it with some of it left to grind. Returns the time to contact.
  float seekRail();

































  bool tryGrind();









































  void startGrind(int bi, float bs, float a);






































  bool nextRail(vec3 end, vec3 d);


















  void leaveRail(float hop, float side);
















  static float seat(int type);

  // how far animate() sinks the board onto the edge; absorbed so entry and exit do not jump
  void popOut(float hop);





  int scoreSpin();











  void land(const Ground &g);

















































































  // ---- skitching: a hand on somebody's bumper ----
  // The car whose rear is within reach and not much faster or slower than the board.
  int bumper() const;

















  static const char *towName(int kind);
















  void grabOn(int i);















  // Coming down on a roof or a bonnet: the board takes off again.
  void hop(Vehicle &c, vec3 cv);












  void letGo(const char *why = nullptr);











  // The car does the work. A and D swing across its tail, every bend throws outwards, and past the corner of the bumper the hand slips.
  void towed(const Input &in);













































































  // ---- per-state updates ----
  void ground_(const Input &in);





























































































































































































































  float stale() const;  // balancing on and on pays less and less
  // Balance drift: nearly calm for the first two seconds, a real fight after four.
  float wobble(float b, float t, float ph) const;



  void air_(const Input &in);
































































































  void grind_(const Input &in);























































  void step(const Input &in);







































































  void animate();  // poses board and body, defined below
  void write(Snap &s) const;




















};
extern  Skater sk8;
