#pragma once
// ============================================================================
//  6. CHARACTERS
//     A person is 23 joint positions. The same representation is posed by the
//     animator, simulated by the bail ragdoll, recorded for replays and skinned
//     every frame, so all of those blend freely.
// ============================================================================

enum Joint {
  J_PELVIS,
  J_CHEST,
  J_NECK,
  J_HEAD,
  J_LOOK,
  J_SHL,
  J_ELL,
  J_HAL,
  J_SHR,
  J_ELR,
  J_HAR,
  J_HIPL,
  J_KNL,
  J_ANL,
  J_HIPR,
  J_KNR,
  J_ANR,
  J_TOEL,
  J_TOER,
  J_SOL,
  J_SOR,
  J_PML,
  J_PMR,
  J_N
};  // SO: sole under the ankle. PM: a point off the palm; the further out, the tighter the grip
struct Skel {
  vec3 j[J_N];
  uint8_t hid = 0;  // hands that are in a pocket and not drawn: 1 left, 2 right. Set by the pocket poses of walkSkel() alone
};
static const float THIGH = .43f, SHIN = .42f, ANKLE = .082f;
extern  float UARM , FARM , SHOULDER , BROAD ;  // figures.h sets those of real arms

enum Part { PART_STREET, PART_INDOORS, PART_RUNS, PART_DRESSED };  // how the season dresses him, see seasons.h. INDOORS: only the summer does; DRESSED: as he is
struct Look {
  vec3 skin, top, pants, shoe, hair, hat;
  int hatT = 0, topT = 0, hairT = 0, bag = 0;
  float baggy = 1, scale = 1, bulk = 1;
  vec3 bagC{.2f, .2f, .22f};
  vec3 top2{.80f, .78f, .72f}, sole{.86f, .84f, .78f}, trim{.8f, .8f, .8f};
  float belly = 0, age = 0;  // age 0 young .. 1 old
  int shoeT = 0, beard = 0, hold = 0;
  int wear = 0;
  int glasses = 0, face = 0, eyes = 0, makeup = 0, seed = 0;
  int part = PART_STREET;
  int town = 0;  // above 0: somebody of the street, with one of the faces only they have and brows, lids and lips by this number, 1..255. The player's own are drawn as they always were
  int pat = 0, legT = 0;  // how the top is made and the trousers are cut: small print for near by, see tailored(). 0: plain
  bool shirt = false;    // topT 0: buttons down the front and a collar
  vec3 glove, hood;  // with WR_GLOVES, WR_HOOD
  bool freckles = false;
  bool longS = false, fem = false, skirt = false, stripes = false, open = false, phones = false, capBack = false, hero = false;
};  // pat, by top. Pullover: 4 stripes round 6 polo 7 print 8 knitted 9 a band 10 a small patch. Shirt: 1 buffalo check 2 fine check 3 stripes 5 tartan. Hoodie: 1 zip + 2 letters. Jacket: 1 denim 2 leather 3 parka 4 quilted. Coat: 1 two rows of buttons. Suit: 3 pinstripe
    // legT 0 chinos 1 jeans 2 pressed 3 jogging 4 cargo
    // topT 0 tee 1 hoodie 2 jacket 3 long coat 4 suit 5 puffer 6 track top   hatT 1 beanie 2 cap 3 bucket 4 fedora 5 hood up 6 peaked service cap 7 hard hat 8
    // cook's hat 9 head scarf 10 turban   bag 1 backpack 2 shopping 3 briefcase 4 shoulder bag hairT 0 short 1 long 2 afro 3 shaved 4 ponytail 5 bob 6 spiky 7 cornrows 8 receding 9
    // bun 10 mohawk 11 side parting 12 brushed up 13 short curls 14 wavy to the shoulders   shoeT 0 skate shoe 1 leather 2 boot   beard 1 goatee 2 full 3 stubble   hold 1 phone 2 coffee
    // glasses 1 thin 2 dark 3 brown 4 sunglasses 5 thin sunglasses   face 0..7 a shape, see faceOf   eyes 0 brown 1 hazel 2 blue 3 green   makeup 0..3
    // seed 0..99: small differences between two of the same, and when they blink
enum Wear {
  WR_BELT = 1,
  WR_BADGE = 2,
  WR_VEST = 4,
  WR_APRON = 8,
  WR_CAMERA = 16,
  WR_SCARF = 32,
  WR_SHORTS = 64,
  WR_BRASS = 128,
  WR_POUCH = 256,
  WR_PATCH = 512,
  WR_TIE = 1024,
  WR_GLOVES = 2048,
  WR_HOOD = 4096,
  WR_BUNKER = 8192  // a fire fighter's coat and trousers: bands that shine back
};  // Look::wear, extras worn on top: duty belt with holster, badge, reflective vest, apron, camera round the neck, scarf, short trousers, two rows of brass
    // buttons, waist pouch, shoulder patches, collar and tie, gloves, a hood hanging over a jacket or coat

vec3 ik2(vec3 a, vec3 &c, float l1, float l2, vec3 pole);













// Palm direction of a relaxed hand: the thumb side turns to the front of the body.
vec3 restPalm(vec3 fd, vec3 front, vec3 spine, int q);



       vec3 torso(float v, bool fem);
struct BodyIn {
  vec3 pelvis, up, hipR, spine, shR, anL, anR, toeL, toeR, haL, haR, look, kneeL, kneeR, elbL, elbR, upL{0, 1, 0}, upR{0, 1, 0}, pmL{0, 0, 0}, pmR{0, 0, 0};
  float shW = .185f, girth = 1;
  float sunk = 0, palm[2] = {1, 1};  // sunk: hands in the pockets may be inside the clothes; palm: how far the palms given here count, 0 as they hang
};
Skel solveBody(BodyIn b);






































// ---- rigid parts ----
// Heads, hair, hats, hands and shoes are modelled once in their own frame (x forward, y up, z right) and stamped with a palette;
// a template vertex stores (palette slot, shade) in its colour.
enum Slot { C_SKIN, C_FACE, C_EAR, C_WHITE, C_HAIR, C_HAT, C_HAT2, C_SHOE, C_SOLE, C_TRIM, C_TIP, C_N };
vec3 slot(int c, float shade = 1);
// swell: how far a full beard (template colour b) and a goatee (a) stand out from the face
// What a face does just now, for the next drawPerson(): where the eyes go against the head (-1..1, right and up) and how much he talks. Fits the spare byte of its corners, 255: left to the shader.
struct FaceNow {
  float side = 0, up = 0, talk = -1;
  uint8_t code() const;
};
extern  FaceNow gFace;
#include "bodies.h"
void stamp(MB &m, const Mesh &t, const mat4 &X, const Finish *pal, vec2 swell = {0, 0}, vec2 mark = {0, 0});
































void sheet(Mesh &o, int nu, int nv, const std::function<vec3(float, float)> &P,
                  const std::function<vec3(float, float, vec3)> &C);























float curve(const float (*t)[2], int n, float x);










// Skull and face: front, back and side profiles with the features pushed out of them. th = 0 is the nose, y runs chin to crown.
// Above the brow every head is the same, so that hair and hats fit all of them.
struct FaceK {  // how one face departs from the common one; metres, or shares
  float jaw = 0, chin = 0, noseL = 0, noseW = 1, noseH = 1, lip = 1, cheek = 0, bone = 1, ridge = 1, lower = 0, age = 0, gap = 0, wide = 0, soft = 0;  // gap: eyes further apart, wide: the whole face, soft 1: eyes lie less deep
};
static const int FACES = 8;  // of each sex, for the player to choose from; 6 and 7 have the broader noses and fuller lips
static const int HEADS = 40;  // with those of the street; the last eight as 6 and 7
const FaceK &faceOf(int k, bool fem);





































vec3 headP(float th, float y, bool face, const FaceK &K = FaceK());






































// Every face shape at three levels. The features are painted by the shader (id 18 in FS_SCENE), so uv is a place on the common face: metres from the
// middle over the cheek to the back, and height. Colour b and a: where a full beard and a goatee grow.
float beardAt(float x, float y, bool goat);




const Mesh &headMesh(int q, bool fem, int k);

















































































void warmHeads(int i);


vec3 headOff(vec3 p, float t);
static const int HAIRS = 15;
const Mesh &hairMesh(int type, bool hat, bool lo, int fringe = 0);






















































































































































































const Mesh &hatMesh(int type, int q);




























































































































































































extern  const vec3 PHONE;  // half of one, metres
// Left hand, wrist at the origin: x along the fingers, y off the back of the hand, z on the thumb side. Mirrored for the right.
// grip 0 at rest, 1 a fist round a handle, 2 round a cup.
const Mesh &handMesh(int grip, int q);





















































// Shoes: ankle at the origin, toe along +x, sole at y = -ANKLE. 0 sneaker, 1 leather, 2 boot. uv: x round the shoe, y along it, for shoe() in FS_SCENE.
const Mesh &shoeMesh(int type, int q);














































// ---- skinning ----
struct Sec {
  vec3 c, a, b;
  float f = 1, k = 1;
  vec3 col;
  Mat mat = M_CLOTH;
  float sq = 0, fo = .5f, rp = 0;
};             // cross-section: a = half width, b = half depth, f and k scale the front and back halves, sq squares off the front, fo folds the shader draws: across the tube above .5, along it below; rp how uneven the outline is
enum Garment { G_NONE, G_PULL, G_SHIRT, G_HOODIE, G_JACKET, G_COAT, G_SUIT, G_PUFFER, G_TRACK, G_LEG, G_CUFFED, G_SLEEVE, G_KNIT, G_SKIRT, G_RIB, G_SHORT };  // CUFFED: sleeve of a shirt, KNIT: of a pullover, SHORT: of a tee
struct Skin {  // lofted cloth and limbs, plus trim laid on the last tube
  MB *mb = nullptr;
  int n = 0, sg = 0, lap = 0;
  vec3 P[36 * 33], N[36 * 33], la[2], ld[2];
  uint8_t fab = 60;      // cloth of what is drawn next, for id 31 in FS_SCENE: 30 jersey 45 knitted 60 woven 75 wool 90 denim 112 leather 120 smooth
  uint8_t gar = 0;       // which garment, for garment() in FS_SCENE: G_ below | variant << 4. The shader sews on what is too fine to model: seams, buttons, pockets, checks
  float from = 0, till = 0;  // where a tube starts along itself, or ends: uv.y counts from there. Trunk: height over the pelvis + 1; sleeves and legs end at 1
  float lr = 0, ll = 0;  // the first lap rows of a tube are kept off the thighs: start, direction, radius and length of each
  // How cloth lies over what was drawn before it, seen from a line down the middle of trunk and thighs: h along the trunk, r away from the line, a round it in 0..B.
  struct Hang {
    enum { B = 32, R = 12 };
    vec3 o, up, x, y, low;  // low: the way of the line below the hips, for 1 m of h
    float h[R][B], r[R][B];
    int n = 0;
    static vec2 dir(int k);










    vec3 mid(float q) const;
    vec3 polar(vec3 p, vec3 &d) const;






    void take(const vec3 *P, int rows, int seg, bool down);
























    // The cloth's distance at height q in direction k; j the row below, -1 under the hem.
    float at(float q, int k, int &j) const;





  } hang;
  uint32_t first = 0;  // of the corners that belong to this person
  bool upright = false;
  bool cover = false;  // the next tube is cloth over the parts drawn so far
  struct Part { uint32_t at; int n, w; } part[8];
  int parts = 0;
  static constexpr float GAP = .005f;
  // Moves the first rows of P out until they hold what is under them.
  void spread(int rows, bool down);
















































  // What still comes out is pulled in, it cannot be seen there. from, to: corners of the mesh.
  void tuck(int rows, bool down, uint32_t from, uint32_t to, int least = 0);












  static const vec2 *circle(int seg, bool box);









  static const float *waves(int seg, int j);









  uint32_t put(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt);




  void tube(const Sec *s, int n_, int seg, int c0 = 1, int c1 = 1);
















































































  vec3 at(int j, float u, vec3 &nn) const;






  void ribbon(int j0, int j1, float u0, float u1, float w0, float w1, vec3 col, float lift = .004f,
              Mat mt = M_CLOTH);















  // A band with edges that lies on the tube along points of (row, u), rows in fractions.
  void band(const vec2 *q, int m, float w, vec3 col, float up);





















  void apron(int top, const Sec *low, int nl, vec3 col);



























  void print(int j0, int j1, float u0, float u1, vec4 uv);















};
vec3 limbAt(vec3 a, vec3 k, vec3 c, float t, vec3 &d);














struct LSec {
  float t, r, f, k;
  vec3 col;
  Mat mat;
  float fo = .5f;
};  // limb section: position along the limb, radius, front and back bulge, folds
void limb(Skin &sk, vec3 a, vec3 k, vec3 c, vec3 s0, vec3 s1, const LSec *q, int n, int seg, int c0, int c1, const Sec *pre = nullptr, int np = 0, float rp = 0);











Finish faceFinish(const Look &L);










mat4 frame(vec3 x, vec3 y, vec3 z, vec3 p, float s = 1);
















// Body silhouette by height above the pelvis: half width, front depth, back depth.
vec3 torso(float v, bool fem);















vec3 legColour(const Look &L);  // under a skirt; there the trim is a tie or stripes
int lodFor(float dist);  // which level of detail suits a person this far from the camera
#include "figures.h"
void drawPerson(MB &m, const Skel &s, const Look &L, int lod);




























































































































































































































































































































































































































































































































































































































































































































































































































































































































































































































// ---- the board: deck with kicks and concave, grip, graphic, trucks, wheels ----
static const float DECK_Y = .105f, BOARD_HALF = .405f;
void buildBoard(MB &m, vec4 graphic);
























































// ---- skater pose: a vector of parameters, every one eased toward a target ----
// Feet are given on the deck: along the board, height over the grip, across toward the toes, then yaw toward the nose, pitch (toe up) and roll.
enum PoseP {
  P_CROUCH,
  P_BEND,
  P_TILT,
  P_TWIST,
  P_HIPTW,
  P_SHX,
  P_SHZ,
  P_LX,
  P_LY,
  P_LZ,
  P_LYAW,
  P_LPIT,
  P_LROL,
  P_RX,
  P_RY,
  P_RZ,
  P_RYAW,
  P_RPIT,
  P_RROL,
  P_ALX,
  P_ALY,
  P_ALZ,
  P_ARX,
  P_ARY,
  P_ARZ,
  P_GRAB,
  P_N
};
struct Pose {
  float v[P_N] = {};
  float &operator[](int i);
  float operator[](int i) const;
};
Pose restPose();

















float deckRise(float x);



// Board frame: F toward the front (left) foot, U out of the deck, T = toe side. `body` is the up axis the rider balances around.
Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt);


































































// Elbows, forearms and hands stay outside the clothes, whatever a pose asks for. pocket: the hands themselves may go in.
void clearArms(Skel &k, const Look &L, bool pocket = false);






































// ---- walking, jogging, sprinting ----
struct Move {
  float phase = 0, speed = 0, dir = 0, lean = 0, acc = 0, crouch = 0;
};  // dir: way of travel relative to the facing (strafing, backing up); lean: sideways into a turn; acc: -1 braking .. 1 setting off
// Metres covered by one cycle of two steps. Advance phase by speed * dt * TAU / strideOf(speed) and planted feet stay where they are.
float strideOf(float v);



vec3 shoulderAt(const BodyIn &b, int q);
// How one person carries himself: from his seed, sex and age.
struct Bearing {
  float swing, sway, stoop, lift;  // arms, hips, back, feet: 1 is common, stoop 0..1
  float toe, wide, lean, bent, down, odd;  // feet turned out, tracks apart, trunk forward, elbows, eyes on the ground, one arm more than the other
  explicit Bearing(const Look &L);












};
float glance(float t, int seed);




// Which leg carries somebody who stands: -1 left .. 1 right. He stays on one for a while, then the hips go over to the other.
float standOn(float t, int seed);




// A wrist when the phone is at the ear, from the middle of the head: the elbow hangs low in front of the ribs, the hand lies along the jaw.
vec3 callAt(vec3 out, vec3 F);
vec3 callElbow(vec3 out, vec3 F);
// Eyes jump, rest a moment and jump on; they are where the head goes before it gets there.
vec2 darting(float t, int seed);




#include "recorded.h"
BodyIn moveBody(vec3 p, float yaw, const Move &m, const Look &L, float tm);






































































Skel sized(Skel k, vec3 p, float s);



  // a taller or shorter person, feet on the same spot

// ---- pedestrians ----
// Metres one cycle of two steps covers: tall people take longer steps, old ones shorter. Radians of phase for a metre: gaitRate().
float gaitOf(const Look &L);
float cycleOf(const Look &L, float v);



float gaitRate(const Look &L);
// Where the wrists go when arms are folded: the right hand on the left upper arm, the left one under the right elbow. girth: how far his front stands out.
float girthOf(const Look &L);
vec3 foldAt(int q, vec3 ch, vec3 rt, vec3 f, float girth);


// Pose from a walk phase. react throws the hands up (0..1), cheer celebrates, sit folds the legs.
Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed, bool armed = false, float panic = 0);



































































































































































































































// Wardrobe: a character type first, then colours and extras that suit it.
enum Role { RL_ANY, RL_COP, RL_WORKER, RL_TOURIST, RL_COOK, RL_NURSE, RL_DOORMAN, RL_COURIER, RL_CLERK, RL_N };
       Look citizenLook(Rng &r);
// Someone dressed for a job. Police wear a uniform of our own: dark blue, peaked cap, brass shield, blue and gold shoulder patch.
// Gives somebody a face that suits skin and hair, without touching the numbers the rest of him comes from.
void someFace(Look &l);















Look roleLook(int role, Rng &r);































































































































// Draws lots of its own out of what somebody already is, so that nobody else's numbers change.
Rng ownDice(const Look &l, uint32_t h);



// Where a family is from, roughly as the census of 2021 counts it for London, and a figure: slim, common, or heavy, which is one in four.
void townsman(Look &l);









































// A face of the street, once hair and skin are settled.
void townFace(Look &l);









// How it is made: buttons or none, checks or plain, jeans or chinos. The same for the same person all year.
void tailored(Look &l);



























// Anybody in the street: mostly private people, now and then somebody at work.
vec3 worn(vec3 c, float pure);


  // dye that has seen the wash: a street full of people stays quieter than the player and the signs
Look randomLook(Rng &r);

























Look citizenLook(Rng &r);
























































































































































Look skaterLook();


















extern  Look heroLook ;  // what he wears today, see shopping.h
// ---- keyframed poses -----------------------------------------------------------
// A clip is a table of keys. The body is described in its own frame: x forward, y up, z outwards on either side; metres and radians.
enum KeyP {
  KP_T,
  KP_X,
  KP_Y,
  KP_TILT,
  KP_BEND,
  KP_SIDE,
  KP_HTW,
  KP_STW,
  KP_LX,
  KP_LY,
  KP_LZ,
  KP_LP,
  KP_RX,
  KP_RY,
  KP_RZ,
  KP_RP,
  KP_AX,
  KP_AY,
  KP_AZ,
  KP_BX,
  KP_BY,
  KP_BZ,
  KP_LOOK,
  KP_N
};
struct PoseKey {
  float v[KP_N];
};  // time; pelvis forward and height, lean of the whole body, extra bend of the back, lean to the right, twist of hips and shoulders (right side forward);
    // left foot x, sole y, z, toe-up pitch; right foot; left hand from its shoulder along the torso; right hand; gaze
struct Clip {
  const PoseKey *k;
  int n;
  float len() const;
};
extern  const PoseKey CK_JAB[4] ;
extern  const PoseKey CK_CROSS[5] ;
extern  const PoseKey CK_HOOK[5] ;
extern  const PoseKey CK_KICK[6] ;
extern  const PoseKey CK_BAT[5] ;
extern  const PoseKey CK_LAND[3] ;
extern  const PoseKey CK_ROLL[6] ;
extern  const PoseKey CK_UPBACK[6] ;
extern  const PoseKey CK_UPFRONT[6] ;
// Climbing: the root is carried up the wall by the caller; 0..1 is progress, hands are pinned to the edge until about .8.
extern  const PoseKey CK_CLIMB[6] ;
// Over a low wall or a fence: the left hand takes the weight while the legs swing across.
extern  const PoseKey CK_VAULT[4] ;
extern  const PoseKey CK_COWER[2] ;
extern  const PoseKey CK_HANDSUP[2] ;
extern  const PoseKey CK_FALLEN[2] ;
// What he does while nobody touches the controls.
extern  const PoseKey CK_STRETCH[5] ;
extern  const PoseKey CK_WATCH[4] ;
extern  const PoseKey CK_SHAKE[5] ;
#define CLIP(a) \
  Clip { a, (int)(sizeof(a) / sizeof(a[0])) }
extern  const Clip CL_JAB , CL_CROSS , CL_HOOK , CL_KICK , CL_BAT ,
                  CL_LAND , CL_ROLL , CL_UPBACK , CL_UPFRONT , CL_CLIMB ,
                  CL_VAULT , CL_COWER , CL_HANDSUP , CL_FALLEN ,
                  CL_STRETCH , CL_WATCH , CL_SHAKE ;
#undef CLIP

PoseKey keyAt(const Clip &c, float t);
















PoseKey mixKey(const PoseKey &a, const PoseKey &b, float t);




BodyIn poseBody(vec3 p, float yaw, const PoseKey &key, const Look &L, float grip = 0);






























Skel clipSkel(vec3 p, float yaw, const Clip &c, float t, const Look &L, float grip = 0);


// Puts a hand somewhere definite. w 0..1 how much; pole: where the elbow points; palm: the way the palm faces (its length sets the grip, .11 is a fist).
void reachTo(BodyIn &b, int q, vec3 target, vec3 pole, float w, vec3 palm = {0, 0, 0});





// Turns a closed hand so that what it holds sticks out of the thumb side along t.
void gripAlong(BodyIn &b, int q, vec3 t);




// Both hands on a gun pointed along d. kick 0..1 is the recoil; small guns are held at arm's length, long ones close.
void aimPose(BodyIn &b, vec3 d, bool smg, float w, float kick);











// ---- working with finished skeletons ---------------------------------------------
extern  const int8_t PARENT[J_N] ;
// Between two poses, bone by bone, so that limbs keep their length on the way.
Skel blendSkel(const Skel &a, const Skel &b, float t);














Skel moved(Skel k, vec3 from, float y0, vec3 to, float y1);



  // carries a pose along with a body that has moved and turned
