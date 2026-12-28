#pragma once
// ============================================================================
//  9. DRIVING AND CRASHING
//     Rigid bodies on four sprung wheels, wrapped in a lattice of nodes that
//     bends. A contact is a point with a depth: while the metal can still give
//     it only resists with the force the sheet yields at and the lattice takes
//     the depth; once it has folded up the contact turns hard. That is what
//     makes a crash take time and stop a car over half a metre of crumple.
// ============================================================================

static const float CAR_G = 11.5f; // a little more than real, so that cars feel
                                  // planted and fall quickly

// How each car drives, on top of its VehSpec.
struct Feel {
  float front, rear, lean, turn, hand, spin;
  int gears;
  float red, pull;
}; // tyre grip front and rear, share of cornering force that rolls the body,
   // steering quickness, handbrake turn, wheelspin the engine may cause, gears,
   // red line, extra pull for the heavy ones
extern const Feel FEEL[VK_N];

// What a kind of vehicle is like from outside: where its skin is, how far each
// node may move and what it takes to bend it.
struct Hull {
  vec3 rest[LN], shape[LN], lo[LN], hi[LN], invI;
  float give[LN], top[LX], tuck, yield, R, low;
  int skin[LN],
      n = 0; // rest: lattice nodes, shape: the same nodes pulled in to the real
             // outline (bonnet, roof, sloping glass). lo, hi: limits of
             // displacement
  void make(int kind);
};
struct Hulls {
  Hull h[VK_N];
  Hulls() {
    for (int k = 0; k < VK_N; k++)
      h[k].make(k);
  }
  const Hull &operator[](int k) const;
};
extern Hulls
    gHull; // made before the city is known: Game::init makes them again

// The links of the lattice: along each axis and across every face of its cells.
struct Links {
  struct L {
    uint8_t a, b;
    float k;
  };
  std::vector<L> l;
  Links() {
    auto id = [](int i, int j, int k) {
      return (uint8_t)((i * LY + j) * LZ + k);
    };
    auto in = [](int i, int j, int k) {
      return i >= 0 && j >= 0 && k >= 0 && i < LX && j < LY && k < LZ;
    };
    static const int D[9][3] = {{1, 0, 0},  {0, 1, 0},  {0, 0, 1},
                                {1, 1, 0},  {1, -1, 0}, {1, 0, 1},
                                {1, 0, -1}, {0, 1, 1},  {0, 1, -1}};
    for (auto &d : D)
      for (int i = 0; i < LX; i++)
        for (int j = 0; j < LY; j++)
          for (int k = 0; k < LZ; k++)
            if (in(i + d[0], j + d[1], k + d[2]))
              l.push_back({id(i, j, k), id(i + d[0], j + d[1], k + d[2]),
                           std::abs(d[0]) + std::abs(d[1]) + std::abs(d[2]) == 1
                               ? .30f
                               : .16f});
  }
};
extern const Links gLinks;

// A vehicle as the collision code sees it during one tick: axes, mass and its
// skin in the world, bent as it is now.
struct Shell {
  Vehicle *c = nullptr;
  const Hull *h = nullptr;
  vec3 X, Y, Z, O, G, lo, hi, P[LN], i0, i1, i2, v0;
  float im = 0, work = 0, bang = 0, slide = 0;
  vec3 at, away, l0, l1, slideP, slideV, move;
  int foe = -1;
  bool deep = false; // work: energy lost to metal per kilogram; bang: hardest
                     // closing speed this tick, at: where, away: which way is
                     // out of the other body there, l0, l1: corners of the
                     // touching part, body frame, foe: against which vehicle
  void pose(Vehicle &v);

  void fix();

  // stands like a rock
  void set(Vehicle &v);

  vec3 world(vec3 l) const;
  vec3 turnIn(vec3 a) const;
  vec3 local(vec3 p) const;
  float roof(float x) const;

  // height of the undented body x metres ahead of its middle
  vec3 vel(vec3 p) const;
  vec3 spin(vec3 t) const;
  void push(vec3 p, vec3 J);

  // an impulse at a point
  float easy(vec3 p, vec3 n) const;

  // how easily that point moves along n, 1/kg
  // Is a point (body frame, moving at vl) inside the bent body, grown by rad?
  // Gives the way out through the side it came in by. over, under: how far the
  // body the point belongs to reaches below and above it. Out over the top or
  // underneath the whole of that body has to go, not the point alone, or
  // bonnets would act as wedges and lift the car in front (a truck at speed
  // does climb over a car).
  bool inside(vec3 l, vec3 vl, float rad, vec3 &n, float &depth,
              bool sides = false, float over = 0, float under = 0) const;
};

// One contact. n points towards a. b is null when a touches the world.
struct Hit {
  Shell *a, *b;
  vec3 p, n;
  float depth;
  int na = -1, nb = -1, sol = -1;
  float grip = .25f, wide = 1;
  bool soft = false;
  float cap = 1e18f, e = 0, mn = 0, mt = 0, jn = 0, jt = 0, v0 = 0, vt = 0,
        left = 0, part = 1, mid = 0;
  bool level = false;
  vec3 t, an, bn, at, bt, ian, ibn, iat, ibt;
}; // na, nb: the lattice node that touches, -1 when the point lies between
   // nodes; wide: how many nodes' worth of metal resists; left: depth the metal
   // could not take; part: a's share of the crumple; level: two upright cars
   // push each other, mid: half way up the height they share

// ---- finding contacts
// -------------------------------------------------------- A garden wall or
// ledge low enough for a tank, up to the knee, or for eight wheels.
float climbs(int kind);
bool lowWall(const Solid &q, float y, float most = .72f);

struct Contacts {
  std::vector<Hit> hit;
  std::vector<int> near;
  static bool holds(const Solid &s, vec3 p);

  // The way out of a solid for a point inside it that moves at v: through the
  // face it entered by, never one that is buried in a neighbouring solid. from:
  // the middle of the body, which must end up outside.
  bool wayOut(int id, vec3 p, vec3 v, vec3 from, vec3 &n, float &depth) const;

  void add(Shell &a, Shell *b, vec3 p, vec3 n, float depth, int na, int nb,
           float grip, int sol = -1, float wide = 1);

  // Contacts of a body with the land and everything standing on it.
  void world(Shell &s);

  // Inside the wall, or squeezed into it by another car a step ago and still
  // belonging inside.
  bool walled(const Shell &s);

  // The walls of the speedway as one line without joints: a car that slides
  // along them at forty metres a second would hang on the end of a piece sooner
  // or later.
  void rims(Shell &s, const int *rim);

  // Contacts between two bodies: the nodes of each inside the other.
  void pair(Shell &a, Shell &b);

  bool knock(Shell &s, int id,
             int from); // street furniture: true when it gave way
  bool breach(
      Shell &s, int id,
      int from); // a wall under something heavy: true when the house came down
};

// ---- bending
// -----------------------------------------------------------------
float nodeNoise(uint32_t gen, int n, int ch);

// -1..1, the same for one car every time
vec3 clampNode(const Hull &h, int n, vec3 d);

// Pushes the skin in by up to depth along m (body frame), at one node or spread
// around a point. Returns how much the metal took; full is how much of its
// travel is used up.
float dent(Vehicle &c, int node, vec3 at, vec3 m, float depth, float &full);

// One tick of the lattice: springs to its bent shape, links that carry the blow
// through the body, yield. kick: the body's own change of speed (body frame),
// which the loose metal resists.
void bendStep(Vehicle &c, vec3 kick, float dt);

// ---- noises, wreckage and broken parts
// ---------------------------------------
void noiseAt(int sfx, vec3 p, float vol, float pitch = 1);

// Where a part of a car is, body frame: middle and half size. Used when it
// comes off.
void partBox(int kind, int part, vec3 &c, vec3 &h);

bool hasPart(int kind, int part);

// Loose pieces on the road: torn-off car parts and knocked-down street
// furniture.
struct Debris {
  struct Bit {
    bool on = false, still = false;
    int mesh = -1, dent = -1;
    long dentAt = 0;
    vec3 col, c, v, w, h, off;
    quat q;
    int16_t kit = 0;
    float m = 10, t = 0, rest = 0;
  };
  Bit b[DEB_N];
  Rng r{606}; // c: middle, h: half size, off: from the mesh's origin to its
              // middle
  void add(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v,
           vec3 w, vec3 col, int dent, int16_t kit = 0);

  void prop(int id, vec3 v, vec3 hitAt);

  void step(float dt);

  // A moving car kicks what lies in its way.
  void kick(const Shell &s);

  void write(Snap &s) const;
};
extern Debris debris;

extern const char PART_KG[VP_N];
// Takes a part off a vehicle: metal flies away as debris, glass and lamps
// burst. kick: extra speed, world frame.
void tearOff(Vehicle &c, int part, vec3 kick);

// ---- impulses
// ---------------------------------------------------------------- Solves all
// contacts of a tick together. Soft ones are held to the force the metal yields
// at, and bend it by their depth.
void resolve(std::vector<Hit> &hits, float dt);

// Speed at which each kind of street furniture gives way to a 1700 kg car; a
// lighter thing needs more.
bool gives(int kind, float v, float m, float *lim = nullptr);

// A fixture is hit at `at` with closing speed v by something moving at vc, n
// pointing back at it: it flies off, with its noise, water and glass.
struct Leak {
  vec3 p;
  float t;
  int by;
};
extern std::vector<Leak> gLeaks; // broken petrol pumps: a jet of fire, then the
                                 // big one, then it burns for a while
extern std::vector<int>
    gFell; // props this player has knocked over since net.h looked last
void topple(int pi, vec3 at, vec3 n, float v, vec3 vc, int by);

// Feet, boards and bicycle wheels kick traffic cones over.
void kickCones(vec3 p, vec3 v, int by);

// Street furniture gives way when it is hit hard enough, and costs speed by its
// weight.

bool batter(int house, vec3 p, vec3 n, float w, float h, float power, int by);
// What stands on playgrounds falls when something goes off as near as R.
void raked(vec3 at, float R, int by);

// A blow to a building at p on its wall, n out of it. True when that brought it
// down.
bool batter(int house, vec3 p, vec3 n, float w, float h, float power, int by);

// ---- driving
// -----------------------------------------------------------------
float surfaceGrip(int sf);

// What the ground takes from a rolling wheel, as a share of the load on it,
// over what a road takes: lawns and gravel give way under it. Used by every
// wheel but the skateboard's. Under snow only Snow::Feel::drag counts. kg:
// tracks and many wheels spread the weight.
float surfaceDrag(int sf, float kg);

// Height of the ground under a wheel: the tyre is round, so it meets a kerb a
// little early and climbs it.
Ground underWheel(vec3 p, vec3 dir, float r, float yMax, float *mid = nullptr);

// A wall under a track of the tank: what the wheel at p, d ahead along the
// track, is lifted to. The end of the track meets it first, then the whole
// length of it lies on the wall until the middle is over; there he tips.
float overWall(vec3 p, vec3 dir, vec3 in, bool front, float y);

// Ground as a round tyre finds it: how far up the lowest point of the wheel at
// `hub` is pushed. onWall: by a wall low enough to be driven over.
float underTyre(vec3 hub, vec3 dir, float R, float yMax,
                bool *onWall = nullptr);

// Four sprung wheels in a row share the load of one side: the line on which
// they balance, given at the outer two, whose contact points carry the body for
// all.
void fourInLine(const float *y, float T, float &front, float &back);

float gearTop(const VehSpec &s, const Feel &f, int g);

// speed at the red line in gear g
extern std::vector<int>
    gBoom; // aircraft that hit something for good: they go up in the next tick
// What the air does to a plane or helicopter, and the pilot's hands. in.lean: 1
// pulls up or climbs, -1 the other way. aim: throttle of the plane. tilt: how
// fast rotor or propeller turns, 0 .. 1. run[0]: its angle.
void aero(Shell &b, float G_, bool dead, float dt);

// Suspension, tyres, engine and steering of a car for one tick: changes its
// velocity and spin.
void driveCar(Shell &b, float dt);

// ---- damage
// ------------------------------------------------------------------
int doorNode(const VehSpec &s, float x);
// Looks at how far the metal has moved and lets go of whatever could not have
// stayed on.
void shed(Vehicle &c, float bang, vec3 out);

// What a hard hit leaves behind: flakes of paint and trim, crumbs on the road,
// a radiator that bursts and a horn that will not stop.
void scatter(Vehicle &c, vec3 at, vec3 v, float bang);

// A moment after a hard hit it shows what else has gone: the radiator, the
// horn.
void aftermath(Vehicle &c);

// After the contacts of a tick: health, parts, sound, sparks and the news.
void suffer(Shell &s, int by);

// Smoke, fire and loose parts, at any time and in any mode.
void upkeep(Vehicle &c, float dt);

// A shell goes off: cars near it blow up or are thrown, street furniture falls.
// People, police and birds hear of it as of any explosion.

// Petrol: from a broken pump to a burnt forecourt. One takes the next with it,
// and whatever stands there.

// ---- one tick of every vehicle
// -----------------------------------------------
void bikeWrite(const Vehicle &c, VehS &o);
void bikeStep(Vehicle &c,
              float dt); // motorcycles and bicycles, in the bikes module
struct Crash {
  std::vector<Shell> sh;
  std::vector<int> act;
  Contacts con;
};
extern Crash crash;

// Tractor and trailer. The joint works along the road only: what would rest on
// the coupling is weight of the tractor already, and the trailer's nose runs on
// wheels without friction, see driveCar(). So neither the springs nor the
// solver ever see 16 t hanging on a point.

// ---- two wheels
// -------------------------------------------------------------- Motorcycles
// and the BMX. On the ground a bike is a sprung body on two rolling wheels that
// steers by leaning; in the air it is heading, pitch and lean about its centre
// of mass; quarter pipes, rails and walls have their own ways of moving; once
// it has thrown its rider it is a rigid body like any other.

// Scoring lives with the other tricks in the stunts module, which comes later
// in the file.
void bikeTrick(const std::string &name, float pts,
               bool fresh = true); // adds a trick to the running combo; one
                                   // that is not fresh adds no multiplier
bool bikeAgain(int rail);
void bikeDown();
void bikeHold(
    float ptsPerSec,
    float dt); // keeps the combo alive and growing: wheelies, grinds, burnouts
void bikeCue(int ev); // marks the replay: 0 take-off, 1 trick, 2 grind or
                      // wheelie, 3 landing, 5 end of a grind. See TrickRec
void bikeLand(bool clean);
void bikeBail(const char *why);
void bikeNote(const char *s); // a small message that scores nothing

static const float BG = 11.2f; // gravity, the same as the skateboard's
enum BikeMode { BM_ROLL, BM_QUARTER, BM_AIR, BM_GRIND, BM_WALL, BM_TUMBLE };
enum BikePose {
  BZ_NONE,
  BZ_SUPERMAN,
  BZ_CANCAN,
  BZ_NOHAND,
  BZ_NOFOOT,
  BZ_XUP,
  BZ_HEEL,
  BZ_NACNAC,
  BZ_CLIFF,
  BZ_LAZY,
  BZ_TABLE,
  BZ_BARSPIN,
  BZ_WHIP,
  BZ_WALK
}; // WALK: he pushes it, standing on its left
struct BikeTune {
  float lean, leanK, steer, accel, turn, balance, spin, flip, wall, drop;
}; // steepest lean, how fast it leans, steering lock, best acceleration,
   // cornering bonus, wheelie angle, air spin and flip speed, wall and landing
   // speeds that throw the rider
extern const BikeTune BTUNE[4];

struct Bike {
  uint32_t gen = 0;
  int mode = BM_ROLL, man = 0;
  float yaw = 0, th = 0, ln = 0, yawV = 0, thV = 0, lnV = 0, bank = 0, s = 0,
        vl = 0, vy = 0, comp[2] = {}, off = 0,
        crouch = 0; // man: 1 wheelie or manual, -1 stoppie or nose manual. th
                    // nose up, ln right side down; s forward and vl rightward
                    // speed over the ground
  float mBal = 0, mBalV = 0, mT = 0, dist = 0, airT = 0, tl = .5f, slope = 0,
        th0 = 0, turn = 0, rev = 0, slip = 0, skidT = 0, burn = 0, scrape = 0,
        rest = 0, restill = 0, landT = 9, slideD = 0;
  bool wOld = false, sOld = false, manKey = false, popped = false,
       slid =
           false; // tl: seconds until touchdown; slope: pitch of the ground
                  // there; rev: rest of a half turn out of a backward landing
  bool railNear = false, vert = false;
  int vq = -1;
  vec3 vp;
  float psi = 0, psiV = 0, chi = 0, vu = 0;
  quat q0;
  float blend = 1; // over a quarter pipe: path point, turn about the ramp's
                   // normal, flip. q0, blend: eases out of the last pose
  int rail = -1, gType = 0, lastRail = -1;
  float gs = 0, gv = 0, gT = 0, bal = 0, balV = 0, gSide = 1, noGrind = 0;
  vec3 snap; // on a rail
  vec3 wn;
  float wallT = 0;
  float barGo = 0, whipGo = 0, barAsk = 0, whipAsk = 0, still = 0;
  int barN = 0, whipN = 0, hold = 0;
  float holdT = 0;
  bool named = false;
  float ex[BX_N] = {}, crank = 0;
  int pose = 0;
  vec3 lastP, lastV, lastW, fling;
  int over = -1;
  quat lastQ; // fling: how fast the rider leaves the bike when he is thrown; he
              // keeps most of his speed when it stops dead. over: the car he
              // goes over, or -1
  float railYaw = 0, railLean = 0, sleep = 0, cam = 0;
  // the player's bicycle, see cycling.h
  Legs legs;
  bool walk = false; // he is off it and pushes
  float grade = 0, lever = 0,
        trust = 1; // rise over run under the wheels; how far the brakes are
                   // pulled; grip he has felt lately and rides by
  float wash = 0, nose = 0,
        noseV = 0; // how far the front wheel has gone from under him, 1 is a
                   // fall; how far he has gone up over it, radians
  float ask = 0, heldT = 0,
        tip = 0; // the lean his hands ask for, how long the key is down, how
                 // hard he tips over or stands up, rad/s2
  bool free = false; // leaned too far to pedal
  float rock = 0, weave = 0, stuckT = 0;
};
extern Bike gBikes[VEH_MAX];
extern struct BikeIn {
  Input in;
  int id = -1;
} gBikeIn; // the player's keys, for tricks

// Turns the player's keys into controls. Call once per tick for the bike being
// ridden.
VehCtl bikeCtl(const Input &in, const Vehicle &c);

struct WheelHit {
  float lift;
  vec3 n;
  int id, surf;
}; // lift: how far the wheel has to rise to clear the ground, negative in the
   // air
WheelHit wheelProbe(vec3 hub, vec3 f, float R);

float bikeGrip(int surf, vec3 p, bool on);

bool bikeNear(const Vehicle &c); // close enough to hear and to see smoke
void bikeSfx(const Vehicle &c, int s, float vol, float pitch = 1);
float trackYaw(const Bike &b, vec3 v);

// True when a change of speed this large takes the rider off. Whoever hits a
// bike only has to change its v; the next tick throws the rider and raises
// EV_BAIL.
bool bikeThrows(const Vehicle &c, vec3 dv);
struct RailAt {
  int i;
  float s;
  vec3 p, d;
}; // a place on a rail: which one, how far along, where, and which way it runs
struct BikeSim { // one tick of one bike
  Vehicle &c;
  Bike &b;
  const VehSpec &s;
  const BikeGeo &g;
  const BikeTune &t;
  const int k;
  const bool bmx, me, real,
      dry; // real: ridden as cycling.h has it. dry: his motorcycle is out of
           // gas, he gets off and walks it
  const float dt;
  float lost = 0;
  int over = -1;
  vec3
      pushed; // lost: speed that knocking things over cost this tick; over: the
              // vehicle it hit hardest, pushed: what that did to its own speed
  BikeSim(Vehicle &v, Bike &bb, float d)
      : c(v), b(bb), s(v.s()), g(BIKE[bikeIdx(v.kind)]),
        t(BTUNE[bikeIdx(v.kind)]), k(bikeIdx(v.kind)), bmx(k == 3),
        me(v.driver == DR_PLAYER), real(bmx && sim.drives(v.driver)),
        dry(!bmx && v.driver == DR_PLAYER && v.fuel <= 0), dt(d) {}
  bool hit(int key) const;
  bool down(int key) const;
  vec3 F() const;
  vec3 Rt() const;
  float L() const;
  quat rot(float roll) const;
  void pose();

  void ease();

  // ---- the rider comes off ----
  void thrown(float mag, const char *why, vec3 kick, vec3 spin);

  void fall(float mag, const char *why);

  // Pushes the bike out of walls and other vehicles. Returns the speed it met
  // them with, and the way out in n.
  float walls(vec3 &n, bool &jam);

  // One blow between the bike and a vehicle, shared out by their masses: a car
  // sweeps a bike away and hardly slows, a bike that rides into a car stops.
  void shove(Vehicle &o, vec3 w, vec3 at, float vn);

  // A glancing blow is steered along, and he holds on through a harder one of
  // those; a square one stops the bike or throws the rider.
  bool bump(vec3 &vel);

  // ---- taking off ----
  void toAir(bool pop);

  void hop(float ch);

  void predict();

  // Too much front brake: the road holds the wheel, he goes on. g: braking,
  // m/s2. True: he has gone over.
  bool over_(float g, bool held);

  // ---- both wheels (or one) on the road ----
  void roll();

  void balance(float &sp, const bool *on);

  void rollExtras(bool burn, bool lock2, int surf, const bool *on);

  // ---- quarter pipes: the wheels follow the curve ----
  void quarterEntry(const WheelHit *w);

  static float quarterTop(const Solid &q, vec3 p);

  // Walks along the surface from p; past the coping it carries on straight. d
  // is updated to the final direction.
  vec3 along(const Solid &q, vec3 p, vec3 &d, float dist) const;

  void quarter();

  void lip(const Solid &q, vec3 vel, vec3 o);

  void vertAir();

  // ---- in the air ----
  void flips(float ang, float level);

  bool trickOpen() const;
  void airTricks();

  void spinUp(float &a, float goal, float rate, int &n, const char *name,
              float pts);

  void air();

  void touchdown(const WheelHit &w, float lift);

  void landed(bool clean, float imp, int halves, int flip, bool back,
              bool vert);

  // ---- pegs on metal and stone ----
  bool findRail(vec3 at, float rad, float lo, float hi, RailAt &o) const;

  bool seekRail();

  void grindOn(const RailAt &q);

  void landedTurns();

  void grind();

  void offRail(float up, vec3 side, bool pop);

  // ---- riding along a wall ----
  bool wallRide(vec3 v0);

  void wall();

  // ---- on its own: a rigid body on a dozen contact points ----
  void tumble();

  // ---- everything the drawing needs that is not physics ----
  void dress();

  void run();

  void water();
};
void bikeStep(Vehicle &c, float dt);

int bikeFlags(const Vehicle &c);

void bikeWrite(const Vehicle &c, VehS &o);

// The whole snapshot entry of a bike, for whoever needs its rider before the
// garage writes its own.
VehS bikeSnap(const Vehicle &c);

vec3 bikePos(const Vehicle &c);

// and where: the wheels swing round the middle in a flip
float bikeHeading(const Vehicle &c);

// where a camera should look: steady through spins and flips
// ---- people in and on vehicles
// ----------------------------------------------- Everything here works from
// the snapshot alone, so the player, traffic and replays all sit the same way.

// The body posture of one kind of bike in the rider's frame: hips, how far the
// back leans forward (radians from upright), and which way the knees go.
struct Posture {
  vec3 hip;
  float back;
  vec3 knee;
  float look;
};
Posture mixPose(const Posture &a, const Posture &b, float t);

// Joints of someone riding o. effort 0..1 leans the rider into it: pedalling
// hard, tucking down.
Skel bikeSkel(const VehS &o, const Look &L, float effort);

// Where people sit in a car. seat 0 drives; 1 is beside the driver, 2 and 3
// behind, and buses go on row by row.
vec3 carSeat(const VehSpec &s, int seat);

bool closedCab(int kind); // upright seats and flat, bus-like wheels
struct WheelPose {
  vec3 c, n;
  float r;
}; // steering wheel: middle, axis towards the driver, radius, in the body frame
WheelPose steeringWheel(int kind);

Skel carSkel(const VehS &o, const Look &L, float effort, int seat);

// Joints of whoever drives or rides o; passengerSkel for anyone else on board.
Skel riderSkel(const VehS &o, const Look &L, float effort);
[[maybe_unused]] Skel passengerSkel(const VehS &o, const Look &L, int seat);

// ---- helmets, and the riders of traffic
// --------------------------------------
struct HelmetArt {
  GpuMesh shell[2];
  void init();
};
extern HelmetArt helmetArt;
void drawHelmet(const Skel &s, vec3 col, bool far);

// Who is at the controls of a vehicle: the same person for as long as it
// exists.
Look driverLook(const VehS &o);

// Draws everybody on two wheels except the player. b is the frame's dynamic
// mesh.
void drawRiders(MB &b, const Snap &s, const View &v);

// ---- drawing vehicles from a snapshot
// ---------------------------------------- Intact cars are one body mesh, one
// glass mesh and four wheels. Once something is loose or gone the car is drawn
// part by part.

// Hanging parts swing from how the car moves between two drawn snapshots, so
// replays need nothing extra. One per slot of the pool.
struct Hang {
  uint32_t gen = 0;
  float t = 0;
  vec3 p, v;
  float a[VP_LAMP_L] = {},
        w[VP_LAMP_L] = {}; // a, w: angle and speed of every hinge
  static bool hatch(int k);
  static float rest(int k, int i);

  void step(const VehS &o, float now);

  static mat4 slide(float t, float side); // the rear door of a minivan: out of
                                          // its hole, then back along the rail
  // Where a hanging part sits, relative to the body.
  mat4 pose(const VehS &o, int i) const;
};

const std::vector<VehS> &
farTraffic(const Snap &s,
           const View &v); // vehicles that are not in the pool: distant traffic
                           // and parked cars, from the traffic module
// How much a box hides what the live camera follows, 0..1: the lens is about to
// go inside it, or it stands across the line of sight. top: its height at x
template <class F>
static float inTheWay(vec3 p, quat q, vec3 mid, vec3 half, const View &v,
                      bool line, F top) {
  const quat u = qconj(q);
  const vec3 e = qrot(u, v.eye - p) - mid;
  auto out = [&](vec3 a) {
    return std::max(std::max(fabsf(a.x) - half.x, fabsf(a.z) - half.z),
                    a.y > 0 ? a.y - (top(clampf(a.x, -half.x, half.x)) - mid.y)
                            : -a.y - half.y);
  };
  float w = smooth(.40f, .10f, out(e)), deep = 1;
  if (line)
    for (float h : {0.f, v.low}) {
      const vec3 k = qrot(u, v.keep - vec3{0, h, 0} - p) - mid;
      for (int i = 1; i < 24; i++)
        deep = std::min(deep, out(lerp(e, k, i / 26.f)));
      if (v.low <= 0)
        break;
    }
  return std::max(w, smooth(-.04f, .14f, -deep));
}
void drawTank(const VehS &o, const mat4 &X, bool scope);

// Turret, gun and eight wheels. Each wheel stands on the ground below it: with
// four numbers for the springs the middle ones would float over a dip and sink
// into a kerb.
void drawLav(const VehS &o, const mat4 &X, int at, float Z, bool burnt,
             bool scope = false);
