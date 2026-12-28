#pragma once
// ============================================================================
//  14. THE PLAYER
//     On foot, in the water, climbing, fighting, getting into and out of
//     things, being knocked over. Owns every mode except skating itself, and
//     every change from one mode to another.
// ============================================================================

Look crewOf(const Vehicle &c);

// the person seen at the controls, for when he is pulled out
void nightInCells(long fee); // game.h, once everything it tidies is known
void afterHospital(long fee);
Skel rideSkel(); // riding.h
void rideKeys(const Input &in);
Skel sportSkel(); // sports.h
void sportKeys(const Input &in);
bool denAt(vec3 p); // burgle.h: a room behind a door, where he sees out of his
                    // own eyes
struct Player {
  // ---- state ----
  enum Act { A_MOVE, A_AIR, A_LAND, A_ROLL, A_CLIMB, A_VAULT, A_FENCE, A_HIT };
  enum Stage { S_WALK, S_SMASH, S_OPEN, S_PULL, S_IN, S_OUT };
  struct Ledge {
    vec3 edge, n, land;
    float h = 0;
    int car = -1;
    bool over = false;
  };
  Look look = skaterLook();
  Skel sk, loc, from;
  float mixT = 1, mixD = 0;
  Rng r{5150}; // sk: this tick's body; loc: the same in the frame of the
               // player; from: what we are blending away from
  Act act = A_MOVE;
  const Clip *clip = nullptr;
  float clock = 0, actT = 0, actD = 0, sinceMode = 0, deckBuf = 0, shake = 0,
        phase = 0, vy = 0, visY = 0, lean = 0, acc = 0, idleT = 0, footL = 0,
        footR = 0, airT = 0, airTop = 0, windedT = 0, aimW = 0, kick = 0,
        fireT = 0, holdT = 0, flashT = 0, fadeT = 0, dip = 0, heldT = 0,
        poleT = 0, poleS = 0;
  vec3 lever[2]; // where his hands are when he works something that stands
                 // beside him: set leverOn each tick, see trades_tow.inc
  vec3 leverEye;
  bool leverOn = false;
  float leverW = 0;
  vec3 hv, heldP;
  bool ground = true, queued = false, struck = false, board = true,
       sneaking = false;
  int combo = 0, idleClip = -1, plat = -1;
  uint32_t platGen = 0;
  vec3 platP, slope{0, 1, 0};
  Ledge lg;
  vec3 climb0;
  Ragdoll rag;
  int ignoreCar = -1;
  float ignoreT = 0;
  Stage stage = S_WALK;
  int target = -1;
  float stT = 0, side = 1, wire = 0, sitD = .48f;
  vec3 st0;
  bool jacked = false;
  VehMode oldMode = VM_PARKED;
  struct Alarm {
    int id = -1;
    uint32_t gen = 0;
    float t = 0;
  } alarm;
  int nearVeh = -1; // nearVeh: something he could get into from here, for the
                    // HUD. sitD: how long climbing in takes
  int lockNpc = -1, lockCar = -1;
  vec3 markOff, markAt; // armour: from its turret ring to the line he looks
                        // along; where the cross is drawn
  vec3 aimDir{1, 0, 0}, aimAt, camEye,
      camLook{1, 0, 0}; // camLook: through the middle of the picture, not while
                        // he looks behind
  bool aiming = false, lookBack = false,
       stickUp = false; // stickUp: the stick of a pad has been let go since he
                        // set out for a car
  GpuMesh gun[WP_N];
  float
      turn = 0,
      mouseT =
          0; // aimAt: the point being aimed at; camEye: written by the camera;
             // turn: aiming with the keys alone, left and right turn the camera

  vec3 base() const;
  Skel world(const Skel &l) const;
  void blend(float d);

  vec3 slide; // where the body is still seen, relative to where he is
  void shift(vec3 p);

  // elsewhere at once, but the body is seen to slide there
  void go(Act a, float d = 0, float b = .12f);

  void mode(PMode m);

  // ---- changing over from one way of getting about to another ----
  void place(vec3 p, float yaw);

  void toFoot(vec3 p, float yaw);

  void toBoard();

  // SHIFT still held from the sprint is no manual
  void leaveBoard();

  // Straight into the seat; the harness and missions use it.
  void enter(int i);

  void takeWheel();

  void exit();

  // Knocked off his feet, or off whatever he was riding. v: speed of the body
  // in the world.
  void thrown(vec3 v, vec3 spin = {0, 0, 0}, int skip = -1);

  // ---- the world around a standing man ----
  static float floorAt(vec3 p, float yMax);
  // Room for a man here? Checks walls, vehicles and that the floor is where we
  // think it is.
  static bool roomAt(vec3 p, int skip = -1);

  // Somewhere to stand near p, trying wider and wider rings.
  static vec3 freeNear(vec3 p, float yMax);

  float cast(vec3 o, vec3 d, float best, int *sol, int *car) const;

  // Looks for the top edge of whatever stands in the way: reach metres ahead,
  // no higher than hi above the feet. Fences have holes for the toes and may be
  // higher.
  static bool fence(int sol);

  bool findLedge(vec3 d, float reach, float hi, Ledge &o) const;

  // Up to TALL he gets his hands on the edge straight away; higher things are
  // scrambled up first. Returns how far the pull over the edge is, and in k the
  // scramble, 1 when that is done.
  static constexpr float TALL = 2.6f, SCR = .40f;
  float climbT(float &k) const;

  void startClimb(const Ledge &l);

  void climbing(float dt);

  // ---- moving about on foot ----
  void fall();

  void landed(float imp);

  // Vehicles push him about, and knock him down when they come fast enough.
  // Returns true when he went flying.
  bool meetCars();

  void walkOn(float dt);

  // Speed and heading from what is asked for. want: direction on the ground,
  // length 0..1; top: speed to reach.
  void steerBody(vec3 want, float top, float dt, bool strafe);

  static bool iced();
  // How fast his breath comes back: slower in the cold, unless he is dressed
  // for it.
  static float breath();
  vec3 guide{0, 0, 0}; // he walks by himself, this way
  bool led = false, more = false;
  // For one tick: whoever wants him to go on says so in every one, as deeds.h
  // and trades_tow.inc do, and all else ends it by itself. `led` tells them
  // whether he did, or a key of his own has stopped him.
  void lead(vec3 way);
  vec3 wish(const Input &in) const;

  void onFoot(const Input &in, float dt);

  const Clip &idler() const;

  void step_(float v);

  // a footfall every half cycle

  // ---- in the water ----
  void swim0();

  void swimming(const Input &in, float dt);

  // Up a bank, a pier or the river wall. The land's own edge has no solid, so
  // it is found by its height.
  bool climbOut(vec3 d);

  // ---- fists, bat and guns ----
  float lungeV = 0, stow = 0,
        stowT = 0; // stow: the board is under his arm at 0 and on his back at 1
  bool onBack = false,
       deckOut =
           false; // onBack: put there once it stays until he has ridden it.
                  // deckOut: he holds it like a bat, chosen as a weapon beside
                  // `hero.weapon`, which others and saves know by number
  bool hasDeck() const;
  bool swings() const;
  vec3 chestOf(int i) const;

  bool peers() const; // through the binoculars
  bool gunOut() const;
  static bool longArm(); // both hands on it
  // The person or vehicle nearest to a direction, preferring people. Returns
  // false when there is nobody.
  bool pick(vec3 o, vec3 d, float range, float cone, int &npc, int &car) const;

  vec3 muzzle() const;

  float turnedT = 0; // until the wheel may change the weapon again
  // At the hose of a pumper: where the camera looks, as long as the button is
  // down. The rest is in fire.h.
  void hosing(const Input &in, float dt);

  void arms(const Input &in, float dt);

  float clipHit = 0;
  void swing(bool leg);

  void blow();

  void shoot();

  // What a bullet of his finds on a car besides sheet metal: a tyre, or the
  // tank behind the back wheels, which does not take many.
  void softSpot(int i, vec3 at, vec3 d);

  static void armour(int i, vec3 p, vec3 dir,
                     float size); // his gun hits another one, see army.h
  // How far along a ray somebody of height h and half width r stands, or 1e9.
  static float onPerson(vec3 o, vec3 d, vec3 p, float h, float r = .27f);

  // The same for a person of the street, on his feet or lying: then from hip to
  // chest.
  float onBody(vec3 o, vec3 d, int i, float r = .27f) const;

  // What the middle of the picture lies on. People count: a gun beside or over
  // the eye that aims at the wall behind somebody shoots past him.
  vec3 sighted(vec3 o, vec3 f, float far_) const;

  // A round that bursts at p: whoever is right beside it goes down. self: who
  // has been hit already.
  void splinters(vec3 p, int by, int self);

  // One bullet from anybody's gun. by is a DriverKind (0 the player), self the
  // pedestrian who fired it, or -1. Returns how far it went. Goes past people
  // on the shooter's own side, who know to keep out of the line of fire.
  float bullet(vec3 o, vec3 d, float range, float dmg, int by, int self,
               int *struck = nullptr, int *felled = nullptr, int own = -1);

  // ---- getting in and out ----
  vec3 stallP;
  float stallT = 0;
  bool swapped = false; // where he last made headway on his way to a door
  static bool twoWheels(const Vehicle &c);
  float homeSide(const Vehicle &c) const;
  vec3 doorLocal(const Vehicle &c, float sd) const;

  vec3 doorSpot(const Vehicle &c, float sd) const;

  int canEnter(float *how = nullptr) const;

  // The bikes on a rack are drawn with it. One that is taken becomes a real one
  // beside it, and the rack another kind with one less.
  static int rackNear(float bd);

  bool fromRack(int k);

  // ---- pushing: beside the open driver's door of a car nobody sits in, one
  // hand on the wheel and one on the door ----
  int push_ = -1; // the car, while he holds E
  float stuckT = 0;
  static bool pushable(const Vehicle &c);
  vec3 pushSpot(const Vehicle &c) const;

  bool pushing(const Input &in, float dt);

  void beginEnter(int i);

  void stopEnter();

  void giveUp();

  // Out of the seat over the wheel, the legs trailing. Launched sitting, his
  // feet would swing down to the road and stand him up.
  static Skel headFirst(Skel k, vec3 right);

  Skel seated(const Vehicle &c, const Look &look) const;

  static PoseKey mirrored(PoseKey k);

  vec3 handle(const Vehicle &c, float open) const;

  // Halfway in: bent under the roof with the inner leg already inside, or a leg
  // over the saddle.
  Skel ducking(const Vehicle &c, float yaw) const;

  void entering(const Input &in, float dt);

  // Whoever else was on board does not stay for the ride: the fare of a cab,
  // some of the people on a bus.
  void emptyOut(const Vehicle &c, float sd);

  void stopEnterOf(int i);

  // Which side is clear to step out on: 0 when neither.
  float exitSide(const Vehicle &c) const;

  void beginExit();

  void leaving();

  float closeT = 0;
  int closing = -1;
  void bailOut();

  // ---- petrol ----
  float atPump = -9; // when he last stood at one: E is for the pump then, not
                     // for a taxi shift
  float litres = 0, owed = 0,
        pourT = 0; // of this fill, what it comes to beyond whole dollars, till
                   // the next click of the pump
  void refuel(Vehicle &c, const Input &in, float dt);

  // ---- the tank's gun: goes where the camera looks as fast as it can, left
  // mouse fires ----
  void gunner(Vehicle &c, const Input &in, float dt);

  static float landRay(vec3 o, vec3 d, float best);

  // ---- at the wheel ----
  float hornT = 0, hornWas = 0;
  void driving(const Input &in, float dt);

  // ---- knocked about ----
  void limp(const Input &in, float dt);

  // The end of the road: hospital or police station.
  struct Refuge {
    vec3 p;
    float yaw;
    const char *name;
  };
  static const Refuge &refuge(vec3 p, bool law);

  float black() const; // 0 clear .. 1 black, for the camera
  void ending(float dt);

  // What a crash does to him goes by the speed his car really loses in the
  // moment after it, not by how fast it met whatever was in the way.
  struct Knock {
    int veh = -1;
    vec3 was[4], v0; // was: of the car, the last ticks
    float mag = 0, t = -1;
    bool front = false;
  } knock;
  void knocked();

  void events();

  void aboard(const Input &in);

  void offBail();

  void step(const Input &in, float dt);

  // ---- the picture of him ----
  BodyIn standing(float dt);

  BodyIn swimmer() const;

  void pose(float dt);

  Skel doorway(const Vehicle &c) const;

  void hold(BodyIn &b) const;

  // the board rides under the left arm
  // Where the carried skateboard is: under the arm, or across the back when
  // both hands are busy.
  mutable bool put = false; // the board is with the car or strapped to the
                            // bike, and stays there when he is thrown off
  bool carried(vec3 &p, quat &q) const;

  // ---- drawing, from the snapshot only ----
  void makeGuns();

  void drawItem(const Skel &k, int item, vec3 aim = {0, 0, 0});

  // Headlamp, and the lights he clips to whatever bicycle he rides.
  static void lit(MB &b, const Snap &s);

  void draw(MB &b, const Snap &s, const View &v);

  // Cross hairs, or brackets round whoever is locked on. Drawn over the
  // finished picture.
  void sight(const View &v, float a = 1) const;

  void write(Snap &s) const;
};
extern Player player;

// ---- police and gangsters: how they act (what they are is in 53_police.inc)
// ----
float pilotRisk(int slot, vec3 &p, vec3 &v);

vec3 slower(vec3 v, float most);

vec3 turned(vec3 d, float a);

// about the vertical, positive to the right

// ---- people ----

// Somebody strikes or shoots one of them. dmg 0..1 of an ordinary man's health.

// Which way to walk to get on in direction d: straight on, or along whatever
// stands in the way.

// ---- fighting ----
// Where to aim: at his chest, or at the car he sits in, or at one of its tyres.

// Fists, a bat or a nightstick: two at a time come close, the others wait
// around him.

// His round: along the pavement, now and then a stop to look about. Never over
// the road, and never standing in it.

// ---- what the law knows ----

// ---- cars ----

// Makes room in the pool of vehicles: the farthest one nobody would miss goes.

// A place on the road between r0 and r1 metres from the player that he cannot
// see. side: 1 on the way he is going, -1 behind him and heading the same way,
// 0 anywhere.

// Cruisers across the road where he is heading, barriers in the gaps, a spike
// strip on the open lane. left: metres of road between him and the roadblock.
// It is built where he cannot see it: round a corner or far down the avenue.
// The radio tells him, so he can turn off, look for the gap or put his foot
// down.

// Somebody else is having a bad day: a getaway car with a cruiser behind it
// goes past.

// Somebody has rung up about something that happened at p: a car comes to have
// a look, the one on patrol nearby or a new one.

// ---- the helicopter ----
// It keeps above the streets, because the houses are taller than it dares to
// climb, and hangs back about twenty metres with its light on him.

// ---- tyres ----

// ---- every tick ----

// ---- pictures ----

void chopperMesh(Mesh &o, Mesh &blades, Mesh &strip);

// ---- pose the board and the body from the simulation state ----
// Extra state that only the picture depends on; the physics never reads it.
extern struct Rig {
  float vel[P_N] = {};
  vec3 plant, bodyV;
  bool down = false, cycled = false;
  float lastPush = -1, indy = 0, method = 0, twirl = 0;
} rig;

// ---- the harbour in motion
// --------------------------------------------------- River traffic, buoys,
// gulls and the lights of the crossing. Everything here is a function of gTime
// and gEnv alone, so a replay shows it as it was.
struct Harbor {
  enum { RING, FERRY, TUG, BARGE, SAIL_A, SAIL_B, BUOY_R, BUOY_G, N };
  GpuMesh mesh[N];
  bool built = false;
  struct Run {
    int mesh;
    float x, z0, v, L, B;
  }; // v: metres a second along +z
  void build();

  // A lamp seen from anywhere: a small glowing diamond that never shrinks below
  // about a pixel.
  static void bulb(MB &b, vec3 p, vec3 eye, vec3 c, float r, float e);

  void wake(MB &b, vec3 p, float dir, float B, float v);

  void gulls(MB &b, vec3 eye);

  void draw(MB &b, const View &v);
};
extern Harbor harbor;

// Real, stealable vehicles left standing in the lots, yards and stunt spots
// across the river and along the piers; the traffic system only parks at kerbs.
struct Lots {
  struct Spot {
    int kind;
    float x, z, y, yaw, step;
  }; // y: highest ground to stand on. step: spacing of the stalls tried along x
     // when the first is taken
  struct Held {
    int car = -1;
    uint32_t gen = 0;
    bool gone = false;
  };
  std::vector<Spot> spot;
  std::vector<Held> held;
  int tick = 0;
  void init();

  // A clear stall for this vehicle near the spot, once its tile is there to
  // stand on.
  bool place(const Spot &s, vec3 &p) const;

  void step(vec3 c);
};
extern Lots lots;
