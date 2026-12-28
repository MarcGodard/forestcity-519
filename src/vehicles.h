#pragma once
// ============================================================================
//  7. VEHICLES
//     Cars, trucks, motorcycles and bicycles share one description, one state
//     and one pool. Bodies are soft: a lattice of nodes bends when they hit.
// ============================================================================

enum VehKind {
  VK_CAB,
  VK_SEDAN,
  VK_COMPACT,
  VK_SPORT,
  VK_MUSCLE,
  VK_SUV,
  VK_LIMO,
  VK_POLICE,
  VK_VAN,
  VK_TRUCK,
  VK_BUS,
  VK_TANK,
  VK_HELI,
  VK_PLANE,
  VK_SPORTBIKE,
  VK_CHOPPER,
  VK_SCOOTER,
  VK_BMX,
  VK_LAV,  // numbers go into saves: a new kind comes last
  VK_CROSS,  // from here on what is new in city packs, see car_shapes.inc. Games before 0.3 know none of them: over the wire and in saves goes elder()
  VK_PICKUP,
  VK_SALOON,
  VK_HATCH,
  VK_MINIVAN,
  VK_SEMI,     // a tractor unit, and what hangs on it: two vehicles with a joint, see Garage::couple()
  VK_TRAILER,
  VK_STOCK,  // of the speedway, see stock.h
  VK_WORK,   // heavy truck with a body for work: plough, water, a deck for cars. See car_work.inc
  VK_PUMPER,  // fire engine, see car_pumper.inc and fire.h
  VK_N
};
bool modern(int kind);
bool newer(int kind);
int elder(int kind);



int younger(int kind, uint32_t mark);



uint32_t youthOf(int kind);
bool longNose(int kind);  // the same cab
static constexpr float WORK_FWD = .90f;  // how much further forward the work truck has it
bool flies(int kind);
float tankOf(int kind);



// An ambulance is a van in this one paint: the box, the writing and the siren come with it (CarArt::medic), and go when it is sprayed over.
extern  const vec3 MEDIC;
// And a snowplough is a heavy truck in this one: dump body, blade, wing, spreader and lamps come with it (CarArt::plough), without snow a tank for water.
extern  const vec3 PLOUGH;
// The two that come on collection days, see collection.h: a truck without its box (CarArt::bare) under a body that packs. White takes garbage and green bins, each through its own opening, the green one blue boxes.
extern  const vec3 HAULER[2] ;
int hauls(int kind, vec3 col);  // 0 neither
// And one with a deck for a car on it, see trades.h.
extern  const vec3 TOWER;
bool tows(int kind, vec3 col);
struct TowDeck {  // body axes of the truck: it slides back, then tips until its end is on the ground
  static constexpr float HEAD = -.05f, TAIL = -5.45f, TOP = 1.24f, SLIDE = 2.6f, TIP = .334f, PX = -4.2f, PY = 1.12f;
  static constexpr float LEVER = -.72f, LEVER_Y = 1.10f, LEVER_Z = 1.54f, STAND = 2.10f;  // the levers: x, height and side of their knobs, and how far out he stands who works them
  static float slide(float u);
  static float tip(float u);
  static vec3 at(float u, vec3 p);



  static constexpr float DRUM = HEAD - .22f, DRUM_Y = TOP + .17f, WOUND = .085f;  // the winch: its axle, and how thick the cable lies on it
  static float foot();
};
bool ploughs(int kind, vec3 col);
// And a learner with an instructor beside him: a small car in this one white, with a sign on the roof (CarArt::learner).
extern  const vec3 LEARNER;
bool learns(int kind, vec3 col);
extern  const vec3 UNMARKED;  // vans and trucks of the police: nobody else has this colour
bool ofPolice(int kind, vec3 col);
bool medic(int kind, vec3 col);
extern  const vec3 HAUL_AXIS;  // where the blade of a garbage truck hangs
extern  const vec3 ARMY_TANK;
bool nameless(int kind, vec3 col);  // the army's, not the memorial from the park
bool armoured(int kind);
bool shelled(int kind);  // made of the meshes of CarArt, not of BikeArt
bool noCabin(int kind);  // nobody is seen inside, and nothing of the usual car is drawn
enum VehClass { VC_CAR, VC_MOTO, VC_BICYCLE };
struct VehSpec {
  const char *name;
  VehClass cls;
  vec3 half;
  float cy;                               // half: length, height, width halves of the body box; cy: height of its middle above the road
  float wheelR, wheelW, axF, axR, track;  // axle positions along x, half track
  float mass, power, vmax, grip, brake, steer, cgY,
      drive;  // kg, kW, m/s, tyre friction, brake g, max steer angle, centre of gravity, share of drive on the front axle
  int seats;
  vec3 seat, door;
  int value;  // seat: driver's hips; door: where a person stands to get in (left side is -z). value in dollars
  float hold = 1;  // side grip as a share of what the tyres have for braking
};
extern  VehSpec VEH[VK_N] ;
extern  const vec3 HITCH, KINGPIN;  // where the two meet, in body axes of tractor and trailer
static const float TOW = KINGPIN.x + 5.20f;                            // from there to the middle of the trailer's axles

// A city pack's bus is today's forty-foot one, longer at both ends than the one New York has. Before anything is built from the table.
static constexpr float BUS_MORE = .55f;
void fitBus();








void fitVan();






// The everyday cars of a city pack have the sizes of today. Bodies are drawn in the metres of CUT; CarArt::init brings the finished meshes, points and
// pivots to VEH, each axis by its own share. Whatever carries metres of a drawn body elsewhere multiplies them by gFit.
extern  VehSpec CUT[VK_N];
struct Fits {
  vec3 k[VK_N];
  Fits() {
    for (vec3 &a : k) a = {1, 1, 1};
  }
  const vec3 &operator[](int kind) const;
};
extern  Fits gFit;
int cutOf(int kind);  // whose shell a kind is built on: today's police drive sport utilities
void fitCars();












































// ---- the soft body: LX x LY x LZ nodes spread over the body box; d is how far each has moved, in the body frame ----
struct Dent {
  vec3 d[LN];
};  // stored in a ring so that replays show the exact shape at any moment
struct DentPool {
  static const int N = 6000;
  std::vector<Dent> d;
  int at = 0;
  long puts = 0;
  void init();
  int put(const vec3 *s);






};
extern  DentPool gDents;
vec3 latticeRest(const VehSpec &s, int i, int j, int k);



vec3 latticeAt(const VehSpec &s, const vec3 *d, vec3 p);














// Where a wheel sits. susp is 0 with the wheel hanging, SUSP_REST standing still and 1 at the bump stop; d is the lattice (or null). Physics and drawing both
// use this, so a bent axle looks and steers alike.
static const float SUSP_REST = .42f;
float suspTravel(int kind);



vec3 wheelHub(int kind, int w, float susp, const vec3 *d);









void wheelBend(int kind, int w, const vec3 *d, float &toe,
                      float &camber);








enum VehPart {
  VP_BUMP_F,
  VP_BUMP_R,
  VP_HOOD,
  VP_TRUNK,
  VP_DOOR_FL,
  VP_DOOR_FR,
  VP_DOOR_RL,
  VP_DOOR_RR,
  VP_GLASS_F,
  VP_GLASS_R,
  VP_GLASS_L,
  VP_GLASS_RT,
  VP_WHEEL_FL,
  VP_WHEEL_FR,
  VP_WHEEL_RL,
  VP_WHEEL_RR,
  VP_LAMP_L,
  VP_LAMP_R,
  VP_N
};                                            // *_FL: front, left (-z)
enum VehMode { VM_PARKED, VM_RAIL, VM_SIM };  // asleep at the kerb; placed by the traffic system along a lane; full physics
enum VehLight { VL_HEAD = 1, VL_BRAKE = 2, VL_LEFT = 4, VL_RIGHT = 8, VL_REVERSE = 16, VL_SIREN = 32, VL_HORN = 64, VL_FIRE = 128, VL_TAXI = 256, VL_STILL = 512 };  // STILL: the lamps of a siren without its sound
struct VehCtl {
  float thr = 0, brk = 0, steer = 0, lean = 0;
  bool hand = false, horn = false, jump = false, direct = false;  // direct: steer comes from a real steering wheel, 1 is the full lock of this car
};  // thr -1..1 (negative reverses), steer -1..1 (positive turns right), lean -1..1 forward/back on two wheels
enum DriverKind { DR_NONE = -1, DR_PLAYER = 0, DR_CIVIL = 1, DR_COP = 2, DR_RACER = 3, DR_GANG = 4 };
struct Vehicle {  // PARKED and RAIL cars turn into SIM ones when something hits them, and a driverless SIM car that has come to rest goes back to PARKED
  bool on = false;
  float lee = 1;  // share of the air left for a race car behind another
  int kind = 0, id = 0;
  VehMode mode = VM_PARKED;
  uint32_t gen = 0;
  vec3 p, v, w;
  quat q;
  VehCtl in;
  vec3 col{.5f, .1f, .1f};  // p: the point on the road under the middle of the body box; q turns body axes (+x nose, +y up, +z right) into the world; v, w:
                            // velocity and spin of the centre of mass, world frame
  float steer = 0, rpm = 900, thr = 0, spin[4] = {}, susp[4] = {SUSP_REST, SUSP_REST, SUSP_REST, SUSP_REST}, slip[4] = {};
  bool contact[4] = {};
  int gear = 1;
  float lean = 0;  // spin: wheel angle in radians; susp: 0 hanging .. 1 bottomed out
  float health = 1, fuel = 1 /* share of a full tank */, burn = 0, hitT = 9;
  uint32_t broken = 0, loose = 0;
  int lights = 0;
  bool his = false;  // the player has been at its wheel: his to come back to, whatever the paint shop has done to it
  bool engine = false, siren = false, wrecked = false, locked = false, stolen = false, mission = false, guest = false, kept = false;  // guest: another player's, or what he left behind, see net.h. kept: nobody gets in, a customer's car at an honest garage
   // broken: bit per VehPart gone; loose: hanging on
  vec3 d[LN], dv[LN], set[LN];
  bool soft = false;
  int dent = -1;
  long dentAt = 0;
  int driver = -1;
  int lane = -1;
  float laneS = 0, door = 0;
  float idle = 0;  // driver: -1 nobody, 0 the player, else a DriverKind; set: how far each node has bent for good; dent: newest shape in gDents, -1 when
                   // undamaged; door: driver's door, 0 shut .. 1 wide open, below 0 the same on the passenger side; idle: seconds at rest
  float wv[4] = {}, toe[4] = {}, hitV = 0, crushT = 0, shiftT = 0, flipT = 0, fireT = 0, wetT = 0, sndT[3] = {}, exh = 0;
  float heap[4] = {}, slick = 1;  // how far snow lifts each wheel; share of a dry road's grip under them all, 1 outside winter
  float kerb[4] = {};  // height of the ground under the middle of each wheel at the last tick
  float aim = 0, tilt = 0, recoil = 0, loadT = 0, run[2] = {};  // a tank: turret and gun from straight ahead, how far the gun is thrown back, seconds until it is loaded, metres each track has run
  float jet[7] = {}, used = 0;  // of a pumper: how far its water is open (above 1: the monitor), nozzle from p, yaw and pitch, side of the hose, see fx_hose.inc; share of the tank that is gone
  float beaten = 0, ablaze = 0;  // of armour, see army.h: what it has taken, 1 is the end; seconds it still burns
  float slid = 0;    // of a minivan: how far its right rear door stands back, 0 to 1; above 1 it waits before it closes
  int tow = -1;      // the other half of a tractor with trailer, and its gen, see Garage::mate()
  uint32_t towGen = 0;
  int16_t kit = 0, own = -1;  // kit: what a custom shop did to it, in gKits; own: its place in Missions::owns when it is his by right
  bool pushed = false;  // somebody on foot has a hand on its wheel in this tick: `in` is his, thr is how hard he pushes
  int crew[2] = {};  // of a garbage truck: who rides on its steps, in gWardrobe and one more; 0 nobody
  float jolt = 0;  // shake owed to the one at the wheel
  uint8_t rolled = 0;  // wheels for which that is known
  vec3 mark[4];
  int marking = 0, blame = DR_NONE;
  uint8_t pin[LN] = {};  // wv: wheel spin, rad/s; toe: bent axles; hitV: closing speed of the last hit and hitT the seconds since; fireT: seconds in flames;
                         // pin: nodes something is pressing on this tick; blame: the kind of driver who last hurt it
  float boil = 0,
        stuck = 0;  // boil: seconds of steam left in a burst radiator, below 0 once it is empty; stuck: seconds a horn goes on by itself after a crash
  const VehSpec &s() const;
  bool wails() const;
  const char *name() const;
  vec3 dir(vec3 a) const;
  vec3 at(vec3 a) const;
  vec3 fwd() const;
  vec3 up() const;
  vec3 right() const;
  vec3 local(vec3 a) const;
  float yaw() const;



  float speed() const;
  vec3 cg() const;
};
static const int VEH_MAX = 200, PED_HERO = 1000;  // PED_HERO: `who` of an EV_PED_HIT that struck the player; anyone else is an index into Snap::npc

// What the replay needs to redraw a vehicle.
struct VehS {
  vec3 p;
  quat q;
  vec3 col;
  float steer = 0, spinF = 0, spinR = 0, susp[4] = {}, lean = 0, rpm = 0, burn = 0, slide = 0, door = 0,
        ex[10] = {};  // burn: 0 clean .. 1 burnt out (flames show while VL_FIRE is lit); slide: tyres sliding, 0..1
  float thr = 0;
  int8_t gear = 0;
  bool engine = false;  // for the ears: thr -1..1, gear -1 when the car runs on rails and has none
  int16_t kind = -1, dent = -1, pose = 0, kit = 0;
  uint32_t gen = 0, broken = 0, loose = 0;
  int lights = 0;
  int8_t driver = -1;
};
struct DebS {
  vec3 p;
  quat q;
  int16_t mesh = -1, dent = -1;
  vec3 col;
  int16_t kit = 0;
};  // a flying piece: mesh >= 0 is a PropKind, 100 + kind * VP_N + part is a car part. p, q place the mesh as it is modelled: a prop by its foot, a car part in
    // the body frame of its car. dent: the shape a car part was torn off in, for inst()
static const int DEB_N = 40;

// ---- vehicle bodies ----------------------------------------------------------
// A car is cut out of a few smooth master surfaces: a tub (plan outline swept by a height profile), the lid over it (hood and deck)
// and a glasshouse (side sheets, screens, roof). Every panel is a patch of one of them, so neighbours always meet, shut lines are real
// gaps, and the metal has a vertex every 10-15 cm for the soft body to bend.

typedef std::vector<float> Cuts;
typedef std::vector<vec2> Tab;

float spl(const Tab &t, float x);















vec2 bez(const vec2 *p, float t);
Cuts lin(float a, float b, int n);




Cuts cuts(float a, float b, float step,
                 std::initializer_list<float> ex = {});


















struct CarDef {
  Tab plan;                             // half outline (x, z) from the middle of the nose round to the middle of the tail
  Tab sh, ctr;                          // height of the shoulder and of the centre line of hood and deck, along x
  Tab side, nose, tail;                 // how far the skin lies inside the outline at each height
  Tab over;                             // how far the flanks wrap over the top before the lid starts, along x
  float fade = .0045f;  // how far out from the arch its lip runs into the flank, square metres
  float y0, yb, yF, yR, rs, ra, flare;  // underside, top of the rocker, tops of the bumpers, shoulder radius, wheel arch radius, lip of the arch
  float overF, overR;                   // the same at nose and tail
  vec2 A[3], C[3];                      // front and rear edge of the side glass sheet, seen from the side: bottom, control point, top
  float roofUp, crown, roofW, bulge, bowF, bowR, bowT,
      edge;  // arch of the roof along and across, its half width, belly of the side glass, bow of the screens and of the roof edges, rounding of the gutters
  float axF, axR, wy;
};

struct BodySkin {
  CarDef d;
  static const int N = 320;
  vec2 p[N + 1], n[N + 1], rim[N + 1];
  float L = 0;
  explicit BodySkin(const CarDef &c);


































  vec2 at(const vec2 *a, float u) const;









  float ins(float u, float y) const;









  float sh(float u) const;
  float over(float u) const;



  float wTop(float u) const;  // the end of the skin, in the running coordinate of tub()
  vec2 lip(float u, float k) const;



  float uOf(float x) const;







  float rimZ(float x) const;







  float topY(float x, float z) const;



  vec3 top(float x, float z) const;
  // The skin. u runs round the outline; w is the height up to the shoulder, then the way over it and inwards along the top. off lifts the point off the metal.
  vec3 tub(float u, float w) const;














  vec3 nrm(float u, float w) const;




  vec3 skin(float u, float w, float off) const;
  vec3 side(float x, float w, float off = 0) const;



  // Side sheet of the glasshouse: s from the front to the rear pillar edge, h from belt to gutter.
  float len0(float h) const;
  vec3 G(float s, float h) const;











  vec3 roof(float s, float b) const;




  vec3 screen(bool rear, float b, float h) const;






  float sX(float x0, float x1, float h) const;


  // a pillar line leaning from x0 at the belt to x1 at the gutter
  float sA(float w, float h) const;
  float sC(float w, float h) const;
};

// Writes patches of a surface into a mesh, with normals taken from the surface itself so that panels shade as one.
struct Pen {
  MB m;
  float hy = .7f;
  bool in = false;
  explicit Pen(Mesh *o);
  // f(u, v) over a grid of cuts. rim: edges that turn inwards as a dark flange (1 first u, 2 last u, 4 first v, 8 last v). skip(i, j) leaves holes.
  template <class F>
  void grid(const Cuts &U, const Cuts &V, F f, int rim = 0, const std::function<bool(int, int)> &skip = nullptr, float depth = .022f) {
    int nu = (int)U.size() - 1, nv = (int)V.size() - 1;
    if (nu < 1 || nv < 1) return;
    Mesh &o = *m.out;
    uint32_t b = (uint32_t)o.v.size();
    float eu = std::max(1e-4f, fabsf(U[nu] - U[0]) * .004f) * sgn(U[nu] - U[0]), ev = std::max(1e-4f, fabsf(V[nv] - V[0]) * .004f) * sgn(V[nv] - V[0]);
    std::vector<vec3> P, Nn;
    float vote = 0;
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        vec3 q = f(U[i], V[j]), a = f(U[i] + eu, V[j]) - f(U[i] - eu, V[j]), c = f(U[i], V[j] + ev) - f(U[i], V[j] - ev), n = cross(a, c);
        if (len(n) < 1e-12f) {
          float mu = lerp(U[i], (U[0] + U[nu]) * .5f, .05f), mv = lerp(V[j], (V[0] + V[nv]) * .5f, .05f);
          n = cross(f(mu + eu, mv) - f(mu - eu, mv), f(mu, mv + ev) - f(mu, mv - ev));
        }
        n = norm(n);
        P.push_back(q);
        Nn.push_back(n);
        vote += dot(n, q - vec3{q.x * .8f, hy, 0});
      }
    bool fl = (vote < 0) != in;
    float su = 0;
    for (int j = 0; j <= nv; j++) {
      su = 0;
      for (int i = 0; i <= nu; i++) {
        int k = j * (nu + 1) + i;
        if (i) su += len(P[k] - P[k - 1]);
        m.vert(P[k], fl ? -Nn[k] : Nn[k], {su, P[k].y});
      }
    }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++)
        if (!skip || !skip(i, j)) {
          uint32_t k = b + j * (nu + 1) + i;
          if (fl) {
            m.tri(k, k + nu + 2, k + 1);
            m.tri(k, k + nu + 1, k + nu + 2);
          } else {
            m.tri(k, k + 1, k + nu + 2);
            m.tri(k, k + nu + 2, k + nu + 1);
          }
        }
    if (rim) {
      Finish keep = m.st;
      m.st = S(keep.col * .16f, keep.mat == M_CARPAINT ? M_CARPAINT : M_PLAIN, .8f);
      for (int e = 0; e < 4; e++) {
        if (!(rim >> e & 1)) continue;
        int c = e < 2 ? nv : nu;
        auto id = [&](int k) { return e == 0 ? k * (nu + 1) : e == 1 ? k * (nu + 1) + nu : e == 2 ? k : nv * (nu + 1) + k; };
        uint32_t r = (uint32_t)o.v.size();
        vec3 ctr = P[(nv / 2) * (nu + 1) + nu / 2];
        for (int k = 0; k <= c; k++) {
          vec3 q = P[id(k)], n = fl ? -Nn[id(k)] : Nn[id(k)], w = norm(q - ctr);
          m.vert(q, w, {0, 0});
          m.vert(q - n * depth, w, {0, 0});
        }
        for (int k = 0; k < c; k++) {
          m.tri(r + k * 2, r + k * 2 + 2, r + k * 2 + 3);
          m.tri(r + k * 2, r + k * 2 + 3, r + k * 2 + 1);
        }
      }
      m.st = keep;
    }
  }
  template <class F>
  void patch(int nu, int nv, F f, int rim = 0) {
    grid(lin(0, 1, nu), lin(0, 1, nv), f, rim);
  }
  // Four walls and a floor sunk into a surface; f(u, v, depth) with depth in metres below the skin.
  template <class F>
  void recess(float u0, float u1, float v0, float v1, float dep, F f, int nu = 3, bool floor = true) {
    bool k = in;
    in = !in;
    for (int e = 0; e < 4; e++) {
      bool h = e < 2;
      grid(lin(0, 1, h ? nu : 1), lin(0, 1, 1),
           [&](float a, float t) { return h ? f(lerp(u0, u1, a), e ? v1 : v0, t * dep) : f(e == 3 ? u1 : u0, lerp(v0, v1, a), t * dep); });
    }
    in = k;
    if (floor) grid(lin(u0, u1, nu), lin(v0, v1, 1), [&](float u, float v) { return f(u, v, dep); });
  }
  // Turned shape: profile of (radius, distance along the axis).
  void turn(vec3 o, vec3 ax, const Tab &pr, int seg, float a0 = 0, float a1 = TAU);




















  void turnFlat(vec3 c, vec3 a, vec3 b, int seg = 16);







  // flat disc with squarish corners
  void bar(vec3 a, vec3 b, float w, float h, vec3 up = {0, 1, 0});






};
void addMesh(Mesh &o, const Mesh &a, bool mirror = false);
















enum CarLit {
  LT_HEAD_L,
  LT_HEAD_R,
  LT_TAIL,
  LT_BRAKE,
  LT_IND_L,
  LT_IND_R,
  LT_REV,
  LT_ROOF,
  LT_RED,
  LT_BLUE,
  LT_DAY_L,  // diodes that burn whenever somebody drives
  LT_DAY_R,
  LT_HIGH,  // third brake light, in the lid
  LT_N
};                 // meshes that glow, drawn over the lamps while they are on
struct CarModel {  // everything one kind of vehicle is made of, at one level of detail, in body axes
  Mesh body, part[VP_N], pane[VP_N], dpane[4], guts, lit[LT_N], livery[4];
  Shield shield;
  vec3 pivot[VP_N];
  mat4 plate[2];
  int plateOn[2] = {-1, -1};
  vec3 helm, head{2.4f, .65f, .7f}, tail{-2.5f, .75f, .7f};
  vec3 glass[3];    // centres of the left, right and inside mirrors, zero for a missing one
  mat4 dial;        // face of the gauges
  vec2 dialS;       // its size, 0: none
  float helmR = .185f, helmTilt = .42f, floorY = .27f, roofY = 1.4f;  // plateOn: the part each plate is screwed to
  static void fit(Mesh &m, vec3 k);


  static vec2 fit(mat4 &m, vec3 k);




  void move(float x);















  void fit(vec3 k);















};
struct Ln {
  int k;
  float a, b;
};  // a pillar edge: 0 = a metres behind the front edge, 1 = a metres before the rear edge, 2 = at x = a on the belt leaning to b at the gutter
struct Win {
  Ln f, r;
  int door;
};  // a side window between two edges; door 0 front, 1 rear, -1 fixed

struct CarBuild {
  int kind, q;
  const VehSpec &s;
  BodySkin sh;
  CarModel &o;
  const bool hi;
  const float step;  // q: level of detail, 0 near, 1 middle
  const Finish paint = S(0xffffff, M_CARPAINT, .32f), trim = S(0x17191b, M_PLAIN, .55f), rubber = S(0x0e0f10, M_PLAIN, .75f),
               chrome = S(0xced2d6, M_METAL, .16f, 0, .95f), alu = S(0xa9aeb2, M_METAL, .32f, 0, .85f), dark = S(0x08090a, M_PLAIN, .95f),
               pan = S(0x141516, M_PLAIN, .95f);
  Finish pane = S(0x4c5a56, M_PANE, .08f, 0, .14f);
  float privacy = 0;  // how dark the glass behind the front seats is
  Finish dusk() const;
  CarBuild(int k, int lod, const CarDef &d, CarModel &m) : kind(k), q(lod), s(CUT[k]), sh(d), o(m), hi(lod == 0), step(lod == 0 ? .125f : .42f) {
    if (!hi) pane = S(0x10161a, M_METAL, .07f, 0, .30f);
  }
  int n(int a) const;

  // Builds the right-hand half and mirrors it.
  template <class F>
  void both(Mesh &d, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(d, t);
    addMesh(d, t, true);
  }
  template <class F>
  void pair(Mesh &l, Mesh &r, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(r, t);
    addMesh(l, t, true);
  }
  vec3 F(float t, float w, float dep = 0) const;

  // nose: t metres round from the middle, dep metres below the skin
  vec3 B(float t, float w, float dep = 0) const;  // tail
  mat4 on(float u, float w, float off = 0) const;


  // frame on the skin: x to the right of someone facing it, z out
  // A printed panel that follows the skin; side -1 puts it on the left with the text still readable.
  void decal(Mesh &d, float u, float w, float W, float H, vec4 uv, int lr = 1, float em = 0, vec3 tint = {1, 1, 1}, float off = .006f, int nx = 10);



















  static void flag(Mesh &d, const mat4 &X, float W, float H, vec4 uv, float em = 0);



  static void flag(MB &m, const mat4 &X, float W, float H, vec4 uv, float em = 0, vec3 tint = {1, 1, 1});





  // flat printed quad facing local +z
  void gauges(MB &m, const mat4 &X, float W, float H);





  // ---- flanks ----
  float archX(float w, bool rear, bool aft) const;




  float low(float x) const;






  Cuts rows() const;
  float row(float u, float w0, float v) const;



  Cuts cols(float x0, float x1) const;

























  typedef std::function<float(float)> Edge;  // x of a shut line at a height
  static Edge line(float bottom, float top, float y0 = .3f, float y1 = .95f, float bow = 0);





  // Where row v of a panel meets a leaning column: x depends on the height and the height on x (the arch cuts in). Returns the skin coordinates.
  vec2 shut(const Edge &x, float v, float gap) const;








  // The pillar or sill edge you see down a shut line, and what is left when the door is gone.
  void jamb(const Edge &e);








  // Wing or quarter: fixed end x0 at one side, a shut line at the other.
  void wing(Mesh &d, float x0, float x1, const Edge &e, bool atHi);













  void lipAndWell(Mesh &d, bool rear);



























  void rocker(Mesh &d, Finish f);








  // A door: outer skin, inner trim and pocket. Left and right go to different parts.
  void door(int f, const Edge &e0, const Edge &e1, Finish inner, float handleX, float handleY);




































  void handle(Pen &k, float x, float y);










  Finish handleF = S(0x17191b, M_PLAIN, .45f);
  void moulding(Mesh &d, float xa, float xb, float y, float h, float off, Finish f);


  void strip(Pen &k, float xa, float xb, float y, float h, float off, Finish f);














  // ---- lid, cowl and deck ----
  // Both lids: a runs from the outer edge (nose or tail) to the screen, b across.
  float edgeX(bool rear, float z) const;













  vec2 lipAt(bool rear, int i) const;



  float lidZ(float x) const;



  // half width of the opening at x
  std::function<vec3(float, float)> lid(bool rear, float xCorner, float xBase, float bow, float g) const;












  // ---- glasshouse ----
  float at(Ln l, float h) const;
  void glasshouse(const std::vector<Win> &win, float h1, float h2, Finish frame, Finish pillar, bool rearScreen = true, float roofBack = 1);



































































































  void screen(bool rear, Mesh &d, Mesh &gl, float h0 = 0, float mx = .045f, float my0 = .05f, float my1 = .05f);

















  // ---- lamps ----
  struct Bulb {
    float t, w, r;
  };
  // Headlamp: chrome bowls in a dark housing behind a clear, fluted lens. t runs round from the middle of the nose.
  void headlamp(float t0, float t1, float w0, float w1, float dep, std::initializer_list<Bulb> bulbs, float amber0 = 0, float amber1 = 0,
                Finish house = S(0xb9bfc4, M_METAL, .22f, 0, .9f));





















































  // Tail lamp segment. c: 0 red (tail and brake), 1 amber (indicator), 2 white (reverse).
  void taillamp(float t0, float t1, float w0, float w1, int c, float ribs = 60, bool low = true, unsigned glass = 0);



























  // Bumper sweeping from the middle round the corner to the wheel arch. A hole is left for the intake.
  void bumper(bool rear, float yb, float yt, float holeT, float h0, float h1, Finish f, float lipOut = .010f);






























  void chin(bool rear, float y0, float y1, Finish f);









  void bumperStrip(bool rear, float w, float h, float off, Finish f, float t0 = 0);












  // Panel between bumper and lid at nose or tail with rectangular openings cut in it.
  void fascia(Mesh &d, bool rear, float t0, float t1, float w0, std::vector<vec4> holes, Finish f, bool top = true);














































  // Grille in an opening: a dark box with bars. style 0 horizontal bars, 1 egg crate, 2 upright bars, 3 mesh.
  void grille(float t0, float t1, float w0, float w1, int style, int nb, Finish bar, float dep = .06f);




















  void surround(Mesh &d, bool rear, float t0, float t1, float w0, float w1, float b, Finish f, float off = .006f);
















  // ---- trim, glass, inside ----
  Finish mirrorGlass = S(0xffffff, M_SIGN, 0);
  // Turn the housing and glass together. Each normal bisects the angle between the driver and the lane alongside.
  void aimMirror(Mesh &m, size_t start, vec3 c, vec3 g, int side);











  bool boxy() const;  // nothing to see through the back: no mirror inside
  // Two glasses in the tall mirror of such a one, a flat one above a small one that sees wide. The right half of the picture to the rear is what the right one sees:
  // tangents -.06 .. .56 outwards, -.38 .. .12 up, see Renderer::rear. The mesh on the left turns u round by itself.
  void tallGlass(Pen &k, vec3 c, float hz, float hy);












  void mirrors(float x, float y, Finish f, vec3 h = {.055f, .062f, .105f}, bool arm = false);













































  void wipers(bool level = false);



  void seat(Mesh &d, vec3 hip, float w, Finish f, float rec = .30f, float hb = .33f, bool rest = true);

















  void bench(Mesh &d, vec3 hip, float w, Finish f, float rec = .36f, float hb = .31f);









  vec3 keepIn(vec3 p) const;










  // Dashboard, wheel, floor and trims in the space between firewall x1 and rear wall x0. yd: top of the dash.
  void cockpit(float x1, float x0, float yd, float zw, Finish f, float yf = .27f, bool consoleOn = true);































































































































  static void tablet(MB &m, vec3 at);
















  void underside(float yp, float xh, float xt, float w);


















  void exhaust(float x, float y, float z, float r, float L = .22f, bool two = false);










  void antenna(vec3 p, float L, vec3 lean);







  // What the hood hides: engine, battery, radiator, braces. Drawn only when the hood is up or gone.
  void engineBay(float x0, float x1, float w, float y0, float yt, int cyl, unsigned cover);










































  void boot(float x0, float x1, float w, float y0, float yt);















  // A few hundred vertices: the shape beyond 140 m and what collisions sample.
  void silhouette(Mesh &d);











































































  // ---- the models ---------------------------------------------------------------
  // Part of CarBuild: each function dresses one shell. Dimensions in metres; axles, wheels and overall size come from VEH[].
  Finish inner = S(0x6a655c, M_CLOTH, .9f), seatF = S(0x3a3c40, M_CLOTH, .8f);
  bool hasLid[2] = {true, true};
  bool bare = false;  // a truck with nothing on its frame, see CarArt::hauler

  static CarDef defOf(int k);































































































































































































































































































































#include "car_shapes.inc"
#include "car_stock.inc"
#include "car_pumper.inc"
#define WORK_CAB
#include "car_work.inc"
#undef WORK_CAB

  // ---- shared assemblies ----
  void side4(const Edge &a, const Edge &b, const Edge &c, const Edge &d_, float xNose, float xTail, Finish rockerF);










  void arches(Finish rockerF);




  void hood(float xCorner, float xBase, float bow);



























  void trunk(float xCorner, float xBase, float bow, float faceT, float faceY);





































  // Tailgate: the rear screen with its frame, the panel under it, hinged at the roof.
  void tailgate(float faceT, float faceY, float my0 = .06f);
























  void seats(std::initializer_list<vec3> rows, float w);








  void shelf(float x0, float y, float w);









  void setHelm(float fwd = .46f, float up = .30f);
  void plates(float yF, float yR, int partR, float offF = .018f, float offR = .012f);




  void badge(Mesh &d, float u, float w, float W, int i);





  // ---- one after the other ----
  void bigSedan(Finish bump, Finish frame, bool cage);













































  void cage(float x, float y0, float y1, float w0, float w1);









  void doorStrips(float y, float h, float x0, float x1, float x2, float x3, Finish f);





  void cab();

















  void roofLamp(vec3 p);















  void police();













































































  void limo();





















































  void sedan();











































  void compact();

























































  void sport();




























































































































  void roundTail(float t, float w, float r, bool rev);



























  void muscle();



















































































































  void suv();












































































  void van();


































































































































  void truck();



















































































































































































  void busSide(float q_, const std::vector<vec2> &gaps);







































































  // The bus of a city pack: a low-floor one with black glass all round, a hood over the tanks on its roof, and two bands of colour, broken by a slanted sign
  // behind the front wheel. "bus_band", "bus_band2" and "bus_name" in the city's file; without them those of London, Ontario.
  const bool town = gTown.on;
  const float N = town ? BUS_MORE : 0;  // how much further out its two ends are
  static constexpr float BAND[4] = {.81f, .94f, .965f, 1.10f};  // heights of the lower and the upper band
  Finish band(int i) const;
  void townSide(Pen &k, float q_, float xw, const std::vector<float> &e);
































































  void townSkirt();














  void townNose();



















  // White brow with its marker lights over the sign, the bar down the middle of the windscreen.
  void townBrow();

















  void townMirrors();



























  // The tail: an engine door under a closed upper half with a small grille and the route, a stack of four round lamps at each side.
  void townTail();
























































  void townHood();













  struct Edge3 {
    vec3 a, b, up;
  };
   static Edge3 signs[4];
   static Mesh adOn[3];  // where an ad goes on a bus, right, left and behind; its picture from 0 to 1. See BusAds
  bool spare = false;  // built again beside the game, for holes.h: what everybody reads stays as it is
  Edge3 mySigns[4];
  Mesh myAds[3];
  void townLivery(Mesh &d, int i);






















































































  void oldTail();













































  void bus();
















































































































































  void lining(Pen &h, float x0, float x1);








  void busCabin();





















































































































  void extras(Mesh &d);























  // What sets two of a kind apart: signwriting, adverts, stripes. Drawn over the body, one of up to four per vehicle.
  void sheetSign(Mesh &d, float x0, float x1, float h0, float h1, vec4 uv, int lr);














  float scoopY(float x, float z) const;
  void livery(int i);





















































































  void build();
























































































};

// What city buses have written on them where the pack knows the lines: number and destination over the windshield, the number behind, both beside the doors.
struct BusLook {  // of a bus that runs by the timetable, by its number: kept a while after it has gone, for replays
  std::string no, to;
  uint32_t seats = 0;       // which of them are taken, see Buses::SEATS
  float door[2] = {0, 0};   // how far open: front, rear
  float seen = 0;
};
extern  std::unordered_map<uint32_t, BusLook> gBusLook;
extern  uint32_t gRideGen ;  // the bus he rides
extern  bool gRideOut ;  // its doors are open for him
extern  bool gRideList ;  // on board: the list of stops has the keys
extern  bool gBusOffer ;  // a bus stands there with open doors and he can get on
vec3 riderAt(int s);



struct BusSigns {
   static mat4 at[4];       // front, behind, right, left: x along the letters, y up, z out
   static vec2 room[4];     // how large
   static uint32_t gen ;  // the one he drives on a shift
   static int line ;
  static void frame(int i, vec3 a, vec3 b, vec3 up);






  static const GpuMesh &of(uint32_t g);






















};
struct BusAds {  // the pictures of ads.h on the three places of CarBuild::adOn
  static const GpuMesh *of(int place, int ad);












  static vec3 middle(int place);




};
// ---- wheels ----
enum WheelStyle { WS_COVER, WS_POLICE, WS_FIVE, WS_MULTI, WS_AERO, WS_MUSCLE, WS_EXOTIC, WS_SIX, WS_TRUCK, WS_LIMO, WS_BUS, WS_TWIN, WS_BLADE, WS_N };
// Centred on the hub, outer face towards +z. lod 0 near, 1 middle, 2 near but spinning too fast to see the spokes.
void buildWheel(Mesh &o, float R_, float W, int st, int lod);


















































































































































































































extern  std::vector<std::pair<uint32_t, Look>> gHelm;  // cars, by their gen, with somebody known at the wheel
struct CarArt {
  static const int RIDERS = 12, STANDERS = 7, STAND_AT = 5;
  static const int CREW = 7;  // seated stand-ins: six civilians and a police officer
  struct Lod {
    GpuMesh whole, glass, body, part[VP_N], pane[VP_N], dpane[4];
  };  // whole and glass: everything in one piece, for cars that are still in one piece
  struct Husk {
    GpuMesh body, guts, wheel, part[VP_N];
  } husk[VK_N];  // burnt out: bare, rusting metal and ash
  Lod lod[VK_N][2];
  enum { PG_BLADE, PG_LIT, PG_BODY, PG_WATER, PG_WING, PG_LAMPS, PG_N };  // see ploughGear()
  GpuMesh far[VK_N], mids[VK_N], guts[VK_N], lit[VK_N][LT_N], wheel[VK_N][3][3], helm, helmNow, gauge, tank[6], lav[2][5], air[3], plate[CarSigns::PLATES], livery[VK_N][4], medic[3], learner, stock[STOCKS], plough[PG_N], legs, deck[3], monitor[2], haul[2][3], crack[VK_N][8], shard[VK_N][8],
      sitter[2][CREW], rider[3][RIDERS], stander[3][STANDERS], crew;  // rider: people on a bus, near, middle and far; stander: those who hold on to a pole
  Lod bareLod[2];
  GpuMesh bareFar, bareMid;  // of a truck without its box
  Shield shield[VK_N];
  GpuMesh wipe[VK_N];  // wipers at rest
  Mesh shape[VK_N];  // mids: the middle version with glass and wheels baked in, one draw per car. sitter[0] holds a steering wheel, [1] rides along; crack,
                     // shard: windscreen, rear, left, right, then the four door windows
  vec3 pivot[VK_N][VP_N], mid[VK_N][VP_N],
      size[VK_N][VP_N];  // hinge, middle and half size of every part, in body axes. A flying piece (DebS) is drawn around its middle
  struct Info {
    vec3 helm, head, tail;
    float helmR, helmTilt, floorY, roofY;
    mat4 plate[2];
    int plateOn[2];
    mat4 dial;
    vec2 dialS;
    vec3 glass[3];  // as in CarModel
    vec3 pull[2][2];  // where a hook goes on low at nose and tail, beside the plate; the second with that bumper gone
  } info[VK_N];
  // The outermost point there is a hand above the lowest edge: what a cable from ahead reaches without touching the paint.
  static constexpr float PULL_Z = .30f;
  static vec3 pullAt(const CarModel &m, int kind, bool tail, bool bare);






















  static void wheelNow(Mesh &d);































  static void needle(Mesh &d);




  // What makes an ambulance of the van: the box with its writing; 1, 2: the lamps of the left and the right while they flash.
  // The inner legs of a trailer with their feet, wound up. Down they reach LEGS lower.
  static constexpr float LEGS = .43f;
  static void trailerLegs(Mesh &d);







#include "car_work.inc"
  static void roofSign(Mesh &d, float roof);








  // The body of a rear loader: a smooth box, and behind it the hopper, open at the back, with two steps for the crew. part 1: the blade that sweeps through the hopper, about HAUL_AXIS; 2: the lamp alight.
  static void hauler(Mesh &d, int type, int part);






































































  static void ambulance(Mesh &d, int part);
































  static bool axles(int k);
  static constexpr float TANDEM = .66f;  // from the middle between two axles to each
  int wheels[VK_N] = {};  // wheels: how many designs a kind comes with
  static void wheelsFor(int k, std::vector<int> &w);




















  void init(const CarArt *first = nullptr);



















































































































































































































































  void stripped();










































  static Mesh printed(Mesh a, bool across, vec4 uv);
















  static Mesh burnt(Mesh a);













  static Mesh road(Mesh a, float r);






  // grime thrown up along the sills
  // Joints of someone sitting in a car, in body axes. steer: angle of the steering wheel; ride: a passenger, hands in the lap.
  static Skel sit(const Info &f, vec3 hip, float steer, bool ride);
































  // One of those who stand on a bus, each at a pole of the aisle: when most seats are taken. at: his feet, x: where the player is along the aisle, for whom he swings aside round his pole.
  static bool standsAt(int id, uint32_t seats, int q, float x, vec3 &at, quat &t);














  // And how far the player keeps to the other side as he goes by.
  static float sideStep(int id, uint32_t seats, float x);









  static Look standLook(int n);






  // Standing on a bus: feet at the origin, facing x, the pole at POLE before his right shoulder.
  static constexpr vec3 POLE{.27f, 0, .30f};
  static Skel onPole(int n, const Look &l);




















  static Skel onBench(int n);



























  static Look crewLook(uint32_t gen, int driver);








































  // Where a wheel hangs: its hub in body axes.
  static vec3 hub(int k, int i, float susp);
};
extern  CarArt carArt, carArt2;  // carArt2: the second police of a city pack; empty without one
// Where a crash leaves the steering wheel: shoved at the driver, never through him.
vec3 helmPush(const VehSpec &s, const vec3 *d, vec3 helm);



vec3 seatPush(const VehS &o);
// Joints of a car's driver in the world, from the snapshot alone.
// Who has got in with the player, from when to when, so that a replay has them in the car as well. They are the same people who stood at the kerb.
struct Fare {
  float t0, t1;
  uint32_t gen;
  int back;  // in the back, as in a cab
  Look look;
};
extern  std::vector<Fare> gFares;
void fareOut();


void fareIn(uint32_t gen, const Look &l, bool back);






Skel fareSkel(const VehS &o, bool back);









Skel driverSkel(const VehS &o);
















struct Snap;
struct Garage {
  Vehicle v[VEH_MAX];
  Rng r{808};
  uint32_t gens = 0;
  void init();








  int spawn(int kind, vec3 p, float yaw, VehMode m = VM_PARKED, vec3 col = {-1, 0, 0});



















  void remove(int i);


  Vehicle *mate(const Vehicle &c);




  int culprit(const Vehicle &c);



  // Whether the frame of a tractor is under the nose of a trailer that stands on its legs: there the two do not touch.
  static bool under(const Vehicle &a, const Vehicle &b);





  bool riding(const Vehicle &c);  // on the deck of a tow truck
  void couple(int a, int b);
  int hang(int i, vec3 col = {1, 1, 1}, float bend = 0);






  void joint(float dt);
  vec3 paintFor(int kind);

























  int nearest(vec3 p, float maxD, const std::function<bool(const Vehicle &)> &ok = nullptr) const;













  void step(float dt);
  void write(Snap &s) const;
  void solve(float dt);
  void people(float dt);
  void explode(int i, int by = -1);
  void blast(vec3 at, int by, int from = -1);
  void leaks(float dt);
  void hurt(int i, vec3 p, vec3 dir, float amount, int by = -1, bool shot = false);
  void draw(const Snap &s, const View &v);  // below, once Snap is known
};
extern  Garage cars;
// ---- one instant of the world ------------------------------------------------
// Everything that moves is written into a Snap each tick. The live view and the replay both draw from interpolated Snaps, so a replay shows exactly what
// happened.

static const int NPC_N = 72, NPC_ALL = NPC_N + 26, PIGEONS = 20, BIRD_N = PIGEONS + 38,
                 FAR_N = 320;  // people from NPC_N to NPC_ALL belong to the police module: officers and gangsters
enum SnapFlag {
  SNF_GROUND = 1,
  SNF_GRIND = 2,
  SNF_METAL = 4,
  SNF_WET = 8,
  SNF_BAIL = 16,
  SNF_MANUAL = 32,
  SNF_LAND = 64,
  SNF_BRAKE = 128,
  SNF_BOARD = 256,
  SNF_HIDE = 512
};  // BOARD: draw the skateboard. HIDE: the player is inside something closed
enum PMode {
  PM_FOOT,
  PM_BOARD,
  PM_CAR,
  PM_BIKE,
  PM_RAGDOLL,
  PM_SWIM,
  PM_ENTER,
  PM_RIDE,
  PM_SPORT  // sports.h
};  // PM_BIKE: motorcycles and bicycles. PM_ENTER: climbing in or out, nobody steers. PM_RIDE: a passenger on a bus, see riding.h. Among others it goes over the line as PM_FOOT
struct NpcS {
  vec3 p;
  float yaw = 0, phase = 0, speed = 0, react = 0, cheer = 0, phone = 0, talk = 0, clap = 0, gaze = 0;
  int16_t id = -1, pose = 0;
  float a = 0, b = 0;
  int16_t look = -1;
  int8_t hold = 0, kit = 0;
  vec3 pet;
  float petYaw = 0, petPh = 0;
  int16_t item = 0;
  int8_t lean = 0;
};  // id: which person (stable while they exist), -1 empty. pose: PoseKind, a and b its parameters. look: index into gWardrobe. hold, kit: what the hands do. lean: -100 stopping .. 100 setting off
    // and carry (HD_ and KT_ in 50c_hands.inc). pet: the dog on the leash
struct FarS {
  int32_t link = -1;  // a city has hundreds of thousands of pavement links
  int16_t look = 0, id = 0;
  int8_t lat = 0;
  uint8_t kit = 0;
  float s = 0;
};  // somebody too far off to matter: s metres along a link of life.net, lat sixteenths of a metre to the right. kit: KT_ and FG_ bits in 50h_far.inc
struct BirdS {
  vec3 p;
  float yaw = 0, flap = 0, fly = 0, peck = 0;
};
struct RagS {
  int16_t npc = -1;
  Skel k;
};                                                 // a limp body: npc is the slot in Snap::npc it belongs to
static const int RAG_N = 10, RAG_ALL = RAG_N + 6;  // the last ones are the police module's too
struct LawS {
  vec3 p, beam;
  quat q;
  float rotor = 0;
  bool heli = false;
  int16_t armour[6] = {-1, -1, -1, -1, -1, -1};
  struct Strip {
    vec3 p;
    float yaw = 0, half = 0;
  } strip[4];
};  // the police helicopter and where its light falls, vehicles with police livery bolted on, and spike strips (half 0: none)
enum PoseKind {
  PK_NONE,
  PK_RAGDOLL,
  PK_COWER,
  PK_RUN,
  PK_AIM,
  PK_PUNCH,
  PK_SIT,
  PK_DRIVE,
  PK_HANDSUP,
  PK_FALLEN,
  PK_ENTER
};  // NpcS::pose. RAGDOLL: a = index into Snap::rag
struct BinS {
  vec3 p;
  float yaw = 0, tilt = 0;
  int kind = -1;
};  // something put out for collection: kind as Refuse in collection.h, -1 nothing
struct HouseS {
  uint32_t id = 0;
  BinS it[6];
};  // what stands before one house; id 0: no house
static const int HOUSE_N = 40;
struct Snap {
  float t = 0, hour = 17, rail = 17;  // rail: the hour trains go by, see Env
  Skel sk;
  vec3 boardP;
  quat boardQ;
  vec3 pos, vel, up{0, 1, 0};
  float heading = 0, shake = 0;
  int flags = 0, mode = PM_BOARD, veh = -1, item = 0;
  vec3 aim;  // item: what is in the player's hand (a Weapon), + 16 while the muzzle flashes; aim: where he points a gun, 0 when he does not
  NpcS npc[NPC_ALL];
  BirdS bird[BIRD_N];
  VehS veh_[VEH_MAX];
  DebS deb[DEB_N];
  RagS rag[RAG_ALL];
  HouseS house[HOUSE_N];
  FarS far[FAR_N];
  LawS law;
  int trailer() const;




};
float lerpAng(float a, float b, float t);
void mixSnap(Snap &o, const Snap &a, const Snap &b, float t);









































































































// The player, as every other system sees them. p, v and yaw are right in every mode.
enum Weapon { WP_FISTS, WP_BAT, WP_PISTOL, WP_SMG, WP_N };
struct Hero {
  PMode mode = PM_BOARD;
  vec3 p = startAt(), v;
  float yaw = 0;
  int veh = -1;
  float hp = 1, armor = 0, stamina = 1;
  long cash = 40;
  float heat = 0;
  int weapon = WP_FISTS, ammo[WP_N] = {};
  bool has[WP_N] = {true, false, false, false};
  bool dead = false, busted = false;
  float deadT = 0, aim = 0;
  vec3 look{1, 0, 0};  // heat: 0..5 stars; look: where the camera points
  int stars() const;
  bool riding() const;
  void hurt(float a);











};
extern  Hero hero;
static const bool gArmsKnown = (Gear::arms = hero.has, Gear::shots = hero.ammo, true);  // see gear.h
// ---- particles, tyre marks and everything else that glows, smokes or splashes ----
struct Particle {
  vec3 p, v;
  float life, max, s0, s1;
  vec3 c;
  float a;
  int kind;
  float grav, drag, rot;
};
struct HoseHeld {  // the player at the hose of a pumper, see fire.h
  bool held = false, pull = false, gun = false, lift = false;  // pull: he wants water; gun: from the monitor, in the cab; lift: that button has to be let go before it fires anything again
  int car = -1;
  uint32_t gen = 0;
  float side = 1, open = 0;
};
extern  HoseHeld gHose;
struct Fx {
  enum { DROP, VAPOUR, SPARK, LEAF, JET, SHEET, FLAME, MARK, SHADE, CRUMBS, COLUMN };  // matches the particle shader
  std::vector<Particle> ps;
  Rng r{321};
  float acc[16] = {};
  int ripI = 0;
  float trail = 0;
  struct Quad {
    float d;
    PartV v[4];
  };
  std::vector<Quad> qs;
  std::vector<std::pair<float, int>> ord;
  void add(vec3 p, vec3 v, float life, float s0, float s1, vec3 c, float a, int kind, float grav, float drag = 0);


  void spray(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life);



  void ripple(float x, float z);




  // ---- effects other systems ask for ----
  // Each request goes into a log with its moment and its own random seed, so that the cinematic replay shows the same sparks again.
  enum Ask { A_BURST, A_SMOKE, A_FIRE, A_SPARKS, A_SHARDS, A_SPLASH, A_BOOM, A_FLASH, A_TYRE, A_DUST, A_EXHAUST, A_WAKE, A_ARC };
  struct Call {
    float t;
    int what, n, kind;
    uint32_t seed;
    vec3 a, b, c;
    float x, y, z, w, u;
  };
  static const int LOG = 16384;
  std::vector<Call> log;
  long asked = 0;
  float live = -1, shown = -1, at = 0;
  bool past = false;
  std::vector<Particle> kept;  // live: newest moment simulated; at: the moment being simulated; past: a replay is running and the live particles are kept aside
  struct Glow {
    vec3 p, c;
    float r, t, life;
  };
  std::vector<Glow> glow;  // light thrown by fire
  void ask(Ask what, vec3 a, vec3 b, float x = 0, float y = 0, float z = 0, int n = 0, vec3 c = {0, 0, 0}, float w = 0, float u = 0, int kind = 0);






  void burst(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life);


  void smoke(vec3 p, vec3 v, float size, float dark, float life);  // one puff. dark: 0 steam .. 1 burning oil
  void fire(vec3 p, vec3 v, float size, float life);                      // one tongue of flame
  void sparks(vec3 p, vec3 v, int n);
  void arc(vec3 p, float k);  // current jumping from a wire
  void shards(vec3 p, vec3 v, int n);  // broken glass
  void splash(vec3 p, float power, vec3 v = {0, 0, 0});


  // v: how fast it came in
  void explode(vec3 p, float power);



  void flash(vec3 p, vec3 d);  // gun muzzle
  void tyre(vec3 p, vec3 v, float k, int surf);

  // smoke off a sliding tyre, dirt or snow thrown up
  void dust(vec3 p, vec3 v, float k);
  void exhaust(vec3 p, vec3 v, float k);
  void wake(vec3 p, vec3 v, float half);




                                                                                              // something ploughing through water at the surface
  void foam(vec3 p, float rad, float k);  // a patch of white water, gone after a few seconds
  void litter(vec3 p, float rad, float k, vec3 col);





  // glass and bits of trim left lying where something was hit; col: its paint
  void geyser(vec3 p);


  // a broken hydrant
  void run(const Call &q);























































































































  void shine(vec3 p, vec3 c, float rad, float life);








  // ---- marks on the ground: tyre rubber, ruts, scorched road and foam. They carry their time, so a replay of the past does not show marks made later ----
  struct Mark {
    vec3 a, b, sa, sb;
    float ka, kb, t, fill;
    int kind;
    bool disc;
    uint8_t form = 0, cap = 0;  // see skid()
  };
  static const int MARKS = 20000;  // in snow everything leaves tracks; elsewhere the last 5000 are looked at
  long oldest() const;
  std::vector<Mark> marks;
  long marked = 0;
  float filling = 0;  // a clock for tracks in snow and on ice, gone at FILLED: how fast it runs is Weather::fading()
  static constexpr float FILLED = 300;
  double hourWas = -1;
  struct Spout {
    vec3 p;
    float t;
  };
  std::vector<Spout> spout;
  void mark(vec3 a, vec3 b, float w, float k, int surf, float disc, int form = 0, int cap = 0);






























  void skid(vec3 a, vec3 b, float w, float k, int surf = SF_ASPHALT, int form = 0, int cap = 0);

  // tyre mark from a to b on the ground, k 0..1 darkness; joins onto the one that ended at a

  // ---- contact shadows: the dark right under a thing that stands on the ground, whatever the light. Filled while people and vehicles are drawn, emptied by
  // emitQuads ----
  struct Shade {
    vec3 c, a, b;
    float rim, k;
  };
  std::vector<Shade> shades;
  void shade(vec3 c, vec3 a, vec3 b, float rim, float k);

                                    // c: middle on the ground; a, b: half sizes along and across; rim: how far it fades out beyond them, metres; k: 0..1
  void feet(const Skel &s, float d);


























  void under(const VehS &o, float d);





















  int rate(int k, float perSec, float dt);






  // Advances everything to the moment of s. During a replay s comes from the past: the requests logged for the time in between are played back.
  void step(const Snap &s, float dt);




































  void again(float a, float b);





  // What wheels throw up from a wet road: next to nothing at a walk, a low plume in town, behind a lorry on the highway a cloud
  void roadSpray(const Snap &s, float dt);




































  void sim(const Snap &s, float dt);































































































































































  void quad(float d, const vec3 *k, const float (*q)[2], vec3 c, float a, int kind, float seed, float size);






  // A coherent stream: camera-facing strip along a ballistic arc. The shader scrolls streaks along it and breaks it up.
  void jet(const View &v, vec3 f, vec3 p0, vec3 v0, float T, float w0, float w1, float a, float seed, int seg);
















#include "fx_water.inc"
#include "fx_hose.inc"
  void streams(const View &v, vec3 f);






























































  void emitQuads(const View &v);






































































































};
extern  Fx fx;
// ---- what the game tells the player --------------------------------------------
// Missions, police and other systems fill this in; the HUD draws it on the radar, the big map and the screen.
enum BlipIcon {
  BI_DOT,
  BI_GOAL,
  BI_MISSION,
  BI_COP,
  BI_CAR,
  BI_SPRAY,
  BI_GUN,
  BI_HOSPITAL,
  BI_PRECINCT,
  BI_JOB,
  BI_STUNT,
  BI_MONEY,
  BI_ENEMY,
  BI_FRIEND,
  BI_SKATE,
  BI_HOME,
  BI_PLANE,
  BI_HELI,
  BI_TANK,
  BI_SIGHT,
  BI_GAS,
  BI_WORK,
  BI_GARAGE,
  BI_BANK,
  BI_KNOWN,  // another player he has in his phone: his name stands beside the dot on the big map
  BI_STORY,
  BI_TRUCK,  // a truck that waits for whoever wants to work
  BI_FIRE,   // a fire station with its pumper
  BI_N
};
struct Blip {
  vec3 p;
  unsigned col;
  int icon;
  bool edge;
  const char *name;
  bool (*open)() = nullptr;
};  // edge: stays on the rim of the radar when it is far away; name: shown on the big map, may be null; open: on the map only while it says so, as a rink in winter
struct Dash {
  std::vector<Blip> blips;
  void blip(vec3 p, unsigned col, int icon = BI_DOT, bool edge = false, const char *name = nullptr);

  // the list is emptied before every tick: add yours in step()
  bool goalOn = false;
  vec3 goal;
  bool pinOn = false;
  vec3 pin;  // where the job wants the player, and the pin he put on the map himself: the route line leads to the first one that is on
  bool thenOn = false;
  vec3 then;  // where the job goes on to after the goal, for the big map
  bool search = false;
  vec3 searchAt;
  float searchR = 0, searchT = 0;  // the police have lost sight of the player and look for him in this circle; T: 0 just lost .. 1 given up
  std::string task;
  float timer = -1, taxi = -1;  // taxi: dollars on the meter of a cab
  std::string countName;
  int count = 0, countMax = 0;
  float meter = -1;
  std::string meterName;  // the job in one line; seconds left; "CARS 2/5"; a bar 0..1 (damage, trust)
  struct Big {
    std::string a, b;
    unsigned col;
    float dur;
  };
  struct Line {
    std::string who, text;
    float dur;
  };
  std::deque<Big> big;
  std::deque<Line> line;
  float bigT = 0, lineT = 0;
  std::string tip;
  bool tipNow = false;        // said again every tick: about what he stands at, shown where he looks and not in the corner
  float tipT = 0;             // queues: the HUD shows the front one and pops it
  std::string station, song;  // what is on the radio, shown when it changes
  void say(const std::string &a, const std::string &b = "", unsigned col = 0xffc020, float dur = 4);

  // MISSION PASSED / $500
  void talk(const std::string &who, const std::string &text, float dur = 0);

  // subtitles, phone and pager
  float ownT = -1;
  bool owned() const;  // in this tick E is spoken for, and the words with it
  void own(const std::string &t);
  void hint(const std::string &t, float dur = 5);




  // "Press F to get in"
  void clearJob();







};
extern  Dash gDash;
// ---- motorcycles and the BMX: shape, moving parts and drawing ----------------
// A bike is drawn as a handful of rigid parts. BikeRig works out where each one is from the snapshot alone; the rider's hands and feet use the same numbers.

enum BikePart {
  BP_BODY,
  BP_BARS,
  BP_LEGS,
  BP_ARM,
  BP_WHEEL_F,
  BP_WHEEL_R,
  BP_CRANK,
  BP_PEDAL,
  BP_STAND,
  BP_HEADLAMP,
  BP_TAILLAMP,
  BP_N
};  // LEGS: the half of the fork that slides with the front wheel. ARM: the rear swingarm
enum BikeX {
  BX_BARS,
  BX_WHIP,
  BX_CRANK,
  BX_TABLE,
  BX_POSE,
  BX_CROUCH,
  BX_RISE,
  BX_BACK,
  BX_TUCK,
  BX_KICK,
  BX_N
};  // VehS::ex. BARS, WHIP, CRANK: extra bar, frame and crank angles. TABLE: bike laid flat, -1..1. POSE: how far into pose VehS::pose. CROUCH, RISE (off the
    // seat), BACK (hips over the rear wheel), TUCK, KICK (stand down): 0..1
static const float BIKE_SAG = .34f;  // share of the suspension used up by standing still

// Fixed points of each bike in its own frame, metres. head and rake give the steering axis; grip and foot are the right-hand ones, straight ahead.
struct BikeGeo {
  vec3 head;
  float rake;
  vec3 grip, foot, pivot, bb;
  float crankR, susF, susR;
};
extern  const BikeGeo BIKE[4] ;
int bikeIdx(int kind);

struct BikeFrame {  // a rigid placement; at() takes points of the straight, unladen bike
  vec3 p;
  quat q;
  vec3 at(vec3 a) const;
  vec3 dir(vec3 a) const;
  BikeFrame turn(vec3 c, quat r) const;



  BikeFrame shift(vec3 d) const;
  mat4 mat() const;
};
struct BikeRig {
  const BikeGeo *g;
  const VehSpec *s;
  vec3 axis;
  BikeFrame base, body, bars, legs, arm, wheelF, wheelR, crank;  // axis: steering axis, pointing up; base: the bike without tail whips
  explicit BikeRig(const VehS &o);
















  vec3 grip(int right) const;




  vec3 pedal(int right) const;

  // where the ball of the foot goes on the BMX
  vec3 foot(int right) const;





};

struct BikeKit {  // mesh helpers. q: 2 close up, 1 across the street, 0 far off
  MB m;
  int q;
  BikeKit(Mesh *o, int lod) : m(o), q(lod) {}
  int n(int hi) const;
  void st(unsigned c, Mat t = M_PLAIN, float r = .5f, float p = 0);
  void chrome();
  void steel();
  void dark();
  void rubber();
  void plastic();
  void paint(float k = 1);

  // Surface of revolution about the z axis through c. pr is (radius, z); walking from +z to -z over the outside gives outward normals.
  void rev(vec3 c, const std::vector<vec2> &pr, int seg);
























  // Bent tube through p, smoothed; the radius runs from r0 to r1.
  void pipe(const std::vector<vec3> &p, float r0, float r1, int seg, int sub = 5, bool caps = true);














































  void bar(vec3 a, vec3 b, float r, int seg = 8);
  // Closed body lofted along x, tail first: each ring is (x, y, half width, half height).
  void hull(const std::vector<vec4> &r, int seg, float pw = .8f, float z = 0);








  // A print wrapped onto both sides of a hull: rear and front are the ends of its centre line, h its half height. Lettering reads left to right from either
  // side; flip mirrors the picture instead.
  void decal(const std::vector<vec4> &r, float pw, vec2 rear, vec2 front, float h, vec4 uv, bool flip = false);
























  // Curved panel over the unit square, seen from both sides; the inside is dark.
  template <class F>
  void skin(int nu, int nv, F P, bool inside = true) {
    Finish out = m.st;
    nu = n(nu);
    nv = n(nv);
    for (int side = 0; side < (inside && q ? 2 : 1); side++) {
      if (side) m.st = S(0x141416, M_PLAIN, .8f);
      uint32_t base = (uint32_t)m.out->v.size();
      const float e = .01f;
      for (int j = 0; j <= nv; j++)
        for (int i = 0; i <= nu; i++) {
          float u = (float)i / nu, v = (float)j / nv;
          vec3 p = P(u, v), du = P(std::min(1.f, u + e), v) - P(std::max(0.f, u - e), v), dv = P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)),
               nn = norm(cross(du, dv));
          if (side) {
            nn = -nn;
            p += nn * .004f;
          }
          m.vert(p, nn, {p.x, p.y});
        }
      for (int j = 0; j < nv; j++)
        for (int i = 0; i < nu; i++) {
          uint32_t v = base + j * (nu + 1) + i;
          m.tri(v, v + 1, v + nu + 2);
          m.tri(v, v + nu + 2, v + nu + 1);
        }
    }
    m.st = out;
  }
  void rbox(vec3 c, vec3 h, float r, float pitch = 0);








  void bolt(vec3 c, float s, float r = .006f);



  void sticker(vec3 a, vec3 r, vec3 u, vec4 uv, vec3 tint = {1, 1, 1});





  // ---- wheels, built round the origin with the axle along z ----
  void tyre(vec3 c, float r, float hw, float rim, bool wall = false);



















  void rimRing(vec3 c, float r, float hw);












  void disc(vec3 c, float r, float r0, unsigned carrier);



















  void cast(vec3 c, float r, float hw, unsigned col, int spokes);




















  void wire(vec3 c, float r, float hw, int spokes, float hub, float hubW);



























  void chain(vec3 a, float ra, vec3 b, float rb, float z);




















  void sprocket(vec3 c, float r, int teeth, unsigned col);















  void lever(vec3 g, float s, float rx);







  void mirror(vec3 a, vec3 c, float w, float h, bool round);





















  void blinker(vec3 a, vec3 c);






  void plate(vec3 c, float tilt);









   static vec4 tPlate, tShuriken, t900, tNight, tCiao, tBmx, tRace, tFlame;
};
// Printed parts: runs once while the sign atlas is being painted.
void paintBikes();











































struct BikeArt {
  GpuMesh part[4][BP_N][3];
  int verts[4][3] = {};
  void init();





















  // A 900 cc sports machine: alloy twin-spar frame, full fairing, upside-down fork, underslung four-into-one with a can on the right.
  static void sport(BikeKit *k);







































































































































































































































































































































































  // A long, low custom: raked fork, wire wheels, finned V-twin, shotgun pipes and a sissy bar.
  static void chopper(BikeKit *k);

































































































































































































































































































































  // An Italian-style step-through: steel legshield, round headset lamp, bulbous engine cowls, long saddle and a chrome rack.
  static void scooter(BikeKit *k);

































































































































































































































































  // Twenty-inch freestyle bike: chromoly tubes, high-rise bars, rotor and brakes, four pegs, 48-spoke wheels.
  static void bmx(BikeKit *k);



































































































































































































  void draw(const VehS &o, const View &v, float dist);





































};
extern  BikeArt bikeArt;
void drawBike(const VehS &o, const View &v, float dist);
// ---- vehicles as things to bump into, stand on and shoot at ----------------------
// A body is a box with a lower bonnet and boot. All of this works for cars on their side or roof as well.
float bodyTop(int kind, float x);


















bool carNear(const Vehicle &c, vec3 p, float r);




vec3 carVel(const Vehicle &c, vec3 at);
// What a work truck carries outside its hull: the deck wherever it is, the blade, the wing. As carBall(), and always out to a side, never up:
// nobody fits under a deck that comes down, or between it and the road.
float gearBall(const Vehicle &c, vec3 at, float r, vec3 &n);


























// Pushes a ball out of a body. Returns the depth, 0 when it does not touch; n is the way out in the world.
float carBall(const Vehicle &c, vec3 at, float r, vec3 &n);























float carRay(const Vehicle &c, vec3 o, vec3 d, float best);







































float carsRay(vec3 o, vec3 d, float best, int *who = nullptr, int skip = -1);













float carsGround(vec3 p, float yMax, int *who, int skip = -1);


















// ---- limp bodies -----------------------------------------------------------------
// The joints of a Skel as Verlet particles held together by the length of the bones, with bending limits for knees, elbows and hips.
// start() from whatever pose the body is in; step() until settled(); then rise() and keep stepping until standing().
struct Ragdoll {
  vec3 p[J_N], q[J_N];
  float L[33] = {}, t = 0, still = 0, slam = 0, upT = -1;
  int skip = -1, over = -1;
  bool on = false, front = false, wet = false;
  vec3 foot;
  float yaw = 0;
  Skel lie;  // slam: hardest knock so far, m/s. skip: a vehicle that is ignored for the first moments. foot, yaw: where he stands up
  static const int (*bones())[2];





  void start(const Skel &k, vec3 v, vec3 spin = {0, 0, 0}, int skipVeh = -1, float dt = 1 / 120.f);












  void hit(vec3 at, vec3 dv, float dt = 1 / 120.f);


  // a knock at a point: dv is the change of speed right there
  vec3 vel(float dt = 1 / 120.f) const;
  bool settled() const;
  bool standing() const;
  void step(float dt);





































































































































  void rise();

















  Skel raw() const;




  Skel skel(const Look &l) const;



};

// ---- the pose of a passer-by, a policeman or anybody else in Snap::npc -----------
// COWER and HANDSUP: a is how far into it, 0..1. RUN: b > 0 throws the arms up in panic. AIM: a pitch of the gun, b recoil 0..1. PUNCH: a seconds into it, b 0
// jab, 1 cross, 2 hook, 3 kick, 4 bat. FALLEN: lying still, a varies it. The phase of anyone faster than a walk advances by speed * dt * TAU / strideOf(speed).
Skel npcSkel(const NpcS &n, const Look &l, const Snap &s);














































