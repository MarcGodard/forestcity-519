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
static float UARM = .28f, FARM = .27f, SHOULDER = .085f, BROAD = 1;  // figures.h sets those of real arms

enum Part { PART_STREET, PART_INDOORS, PART_RUNS, PART_DRESSED, PART_CAMPUS, PART_MARKET, PART_OFFICE, PART_PARK };  // how the season dresses him, see seasons.h. INDOORS: only the summer does; DRESSED: as he is
// Each adjustment is relative to the chosen face. A missing value keeps the original shape.
struct Sculpt {
  enum { WIDTH, LENGTH, TEMPLES, BONES, CHEEKS, JAW, CHIN, CHINHEIGHT, CHINOUT, EARS, EAROUT,
         EYES, SPACING, TILT, DEPTH, LIDS, RIDGE, ARCH, BROWS,
         NOSE, BRIDGE, PROFILE, REACH, TIP, NOSTRILS, MOUTH, HEIGHT, UPPER, LOWER, SMILE, NECK, MUSCLE, N };
  uint8_t v[N] = {}, brows = 0;
  uint8_t earrings = 0, earSide = 0, nose = 0, metal = 0, watch = 0, bracelet = 0, wrist = 0;
  uint8_t leftInk = 0, rightInk = 0, footwear = 0;
  static int steps(int n) { return n <= 4 ? n : n - 9; }
  static int code(int step) { return step < 0 ? step + 9 : step; }
};
// Older games and the low detail head use the nearest of the four original cuts.
static int shortBeard(int style) {
  return style < 4 ? style : style == 6 || style == 7 ? 2 : style == 9 ? 3 : 1;
}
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
  alignas(4) Sculpt sculpt;
  bool bareWrists() const;
  bool shades() const { return (glasses >= 4 && glasses <= 6) || glasses >= 10; }
};  // pat, by top. Pullover: 4 stripes round 6 polo 7 print 8 knitted 9 a band 10 a small patch 11 double stripe 12 argyle. Shirt: 1 buffalo check 2 fine check 3 stripes 5 tartan. Hoodie: 1 zip + 2 letters. Jacket: 1 denim 2 leather 3 parka 4 quilted. Coat: 1 two rows of buttons. Suit: 3 pinstripe
    // legT 0 chinos 1 jeans 2 pressed 3 jogging 4 cargo
    // topT 0 tee 1 hoodie 2 jacket 3 long coat 4 suit 5 puffer 6 track top   hatT 1 beanie 2 cap 3 bucket 4 fedora 5 hood up 6 peaked service cap 7 hard hat 8
    // cook's hat 9 head scarf 10 turban   bag 1 backpack 2 shopping 3 briefcase 4 shoulder bag hairT 0 short 1 long 2 afro 3 shaved 4 ponytail 5 bob 6 spiky 7 cornrows 8 receding 9
    // bun 10 mohawk 11 crop 12 brushed up 13 short curls 14 wavy to the shoulders   shoeT 0 skate shoe 1 leather 2 boot
    // beard 1 goatee 2 full 3 stubble 4 moustache 5 moustache and stubble 6 chin strap 7 boxed 8 chin tuft 9 sideburns   hold 1 phone 2 coffee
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

inline bool Look::bareWrists() const { return !topT && !longS && !shirt && !(wear & (WR_GLOVES | WR_TIE)); }

static vec3 ik2(vec3 a, vec3 &c, float l1, float l2, vec3 pole) {  // middle joint of a two-bone limb; clamps the target to reach
  vec3 d = c - a;
  float L = len(d), mx = (l1 + l2) * .999f;
  if (L > mx) {
    c = a + d * (mx / L);
    d = c - a;
    L = mx;
  }
  if (L < 1e-3f) return a + norm(pole) * l1;
  vec3 u = d / L;
  float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h = sqrtf(std::max(0.f, l1 * l1 - x * x));
  vec3 p = projPlane(pole, u);
  return a + u * x + norm(p) * h;
}
// Palm direction of a relaxed hand: the thumb side turns to the front of the body.
static vec3 restPalm(vec3 fd, vec3 front, vec3 spine, int q) {
  vec3 t = norm(projPlane(front + spine * .45f, fd));
  return q ? cross(t, fd) : cross(fd, t);
}
static vec3 torso(float v, bool fem);
struct BodyIn {
  vec3 pelvis, up, hipR, spine, shR, anL, anR, toeL, toeR, haL, haR, look, kneeL, kneeR, elbL, elbR, upL{0, 1, 0}, upR{0, 1, 0}, pmL{0, 0, 0}, pmR{0, 0, 0};
  float shW = .185f, girth = 1;
  float sunk = 0, palm[2] = {1, 1};  // sunk: hands in the pockets may be inside the clothes; palm: how far the palms given here count, 0 as they hang
};
static Skel solveBody(BodyIn b) {
  Skel s;
  vec3 *j = s.j;
  j[J_PELVIS] = b.pelvis;
  j[J_HIPL] = b.pelvis - b.hipR * .095f - b.up * .03f;
  j[J_HIPR] = b.pelvis + b.hipR * .095f - b.up * .03f;
  j[J_CHEST] = b.pelvis + b.spine * .36f;
  vec3 nk = norm(b.spine + b.up * .5f);
  const vec3 ahead = norm(cross(b.spine, b.hipR));  // heads are carried in front of the shoulders
  j[J_NECK] = j[J_CHEST] + nk * .138f + ahead * .010f;
  vec3 hd = norm(nk + b.up * .8f + b.look * .25f + ahead * .16f);
  j[J_HEAD] = j[J_NECK] + hd * .131f;
  j[J_LOOK] = j[J_HEAD] + b.look * .2f;
  for (int q = 0; q < 2; q++) {  // the shoulder rises with a raised arm
    vec3 sh = j[J_CHEST] + nk * SHOULDER + b.shR * (q ? b.shW : -b.shW) * (b.shW > .17f ? BROAD : 1), &ha = q ? b.haR : b.haL;
    {
      vec3 f = norm(cross(b.spine, b.hipR)), d = ha - b.pelvis;
      float x = dot(d, b.hipR) / (.235f * b.girth), z = dot(d, f) / (.190f * b.girth), y = dot(d, b.spine), r = sqrtf(x * x + z * z);
      if (r < 1 && r > .01f)
        ha += (b.hipR * (x * .235f) + f * (z * .190f)) * (b.girth * (1 / r - 1) * smooth(0, .5f, r) * smooth(-.38f, -.24f, y) * smooth(.45f, .30f, y) * (1 - b.sunk));
    }  // hands stay outside the clothes
    sh += nk * (.045f * sat(dot(ha - sh, nk) * 2.4f));
    int S0 = q ? J_SHR : J_SHL;
    j[S0] = sh;
    j[S0 + 2] = ha;
    j[S0 + 1] = ik2(sh, j[S0 + 2], UARM, FARM, q ? b.elbR : b.elbL);
    vec3 pm = q ? b.pmR : b.pmL, fd = norm(j[S0 + 2] - j[S0 + 1]);
    if (len(pm) < .01f || b.palm[q] < 1) pm = lerp(restPalm(fd, cross(b.spine, b.shR), b.spine, q) * .07f, pm, len(pm) < .01f ? 0 : b.palm[q]);
    j[q ? J_PMR : J_PML] = j[S0 + 2] + pm;
    int H = q ? J_HIPR : J_HIPL, T = q ? J_TOER : J_TOEL;
    vec3 an = q ? b.anR : b.anL;
    j[H + 2] = an;
    j[H + 1] = ik2(j[H], j[H + 2], THIGH, SHIN, q ? b.kneeR : b.kneeL);
    j[T] = j[H + 2] + ((q ? b.toeR : b.toeL) - an);
    j[q ? J_SOR : J_SOL] = j[H + 2] - (q ? b.upR : b.upL) * ANKLE;
  }
  return s;
}

// ---- rigid parts ----
// Heads, hair, hats, hands and shoes are modelled once in their own frame (x forward, y up, z right) and stamped with a palette;
// a template vertex stores (palette slot, shade) in its colour.
enum Slot { C_SKIN, C_FACE, C_EAR, C_WHITE, C_HAIR, C_HAT, C_HAT2, C_SHOE, C_SOLE, C_TRIM, C_TIP, C_N };
static vec3 slot(int c, float shade = 1) { return {c / 255.f, shade * (180 / 255.f), 0}; }
// swell: how far a full beard (template colour b) and a goatee (a) stand out from the face
// What a face does just now, for the next drawPerson(): where the eyes go against the head (-1..1, right and up) and how much he talks. Fits the spare byte of its corners, 255: left to the shader.
enum HandPose { HP_FIST, HP_CUP, HP_POINT, HP_SPREAD, HP_MOBILE, HP_HANDLE, HP_TRIGGER, HP_TRAY, HP_SHUTTER, HP_RAIL, HP_WHEEL, HP_N };
struct HandNow {
  int pose = HP_FIST;
  float amount = 0;
};
struct FaceNow {
  float side = 0, up = 0, talk = -1;
  HandNow hands[2];
  float glare = 0, cold = 0, fear = 0, joy = 0;
  uint8_t code() const { return talk < 0 ? 255 : (uint8_t)((int)((clampf(side, -1, 1) + 1) * 7 + .5f) << 4 | (int)(sat(talk) * 3 + .5f) << 2 | (int)(clampf(up, -1, 1) + 1.5f)); }
};
static FaceNow gFace;
#include "bodies.h"
static void stamp(MB &m, const Mesh &t, const mat4 &X, const Finish *pal, vec2 swell = {0, 0}, vec2 mark = {0, 0}) {  // mark: whole numbers added to the uv of a face, for face() in FS_SCENE
  auto &o = *m.out;
  const uint32_t b = (uint32_t)o.v.size();
  o.v.resize(b + t.v.size());
  Vtx *d = &o.v[b];
  const bool sw = swell.x + swell.y > 0;
  const float *M = X.m;
  uint8_t cm[8] = {};
  int was = -1;
  for (const Vtx &q : t.v) {  // every person near by passes here each frame: colours are worked out once a run, nothing is made up and copied
    if (const int key = q.c[0] << 8 | q.c[1]; key != was) {
      const Finish &f = pal[q.c[0]];
      const float s = q.c[1] / 180.f;
      const uint8_t n[8] = {MB::b8(f.col.x * s), MB::b8(f.col.y * s), MB::b8(f.col.z * s), 255, f.mat, MB::b8(f.rough), MB::b8(f.emis), MB::b8(f.param)};
      memcpy(cm, n, 8);
      was = key;
    }
    vec3 p = q.p, n = q.n;
    if (sw) p += n * ((q.c[2] * swell.x + q.c[3] * swell.y) / 255.f);
    d->p = {M[0] * p.x + M[4] * p.y + M[8] * p.z + M[12], M[1] * p.x + M[5] * p.y + M[9] * p.z + M[13], M[2] * p.x + M[6] * p.y + M[10] * p.z + M[14]};
    d->n = {M[0] * n.x + M[4] * n.y + M[8] * n.z, M[1] * n.x + M[5] * n.y + M[9] * n.z, M[2] * n.x + M[6] * n.y + M[10] * n.z};
    d->uv = q.uv;
    if (q.c[0] == C_FACE) d->uv = d->uv + mark, cm[3] = gFace.code();
    memcpy(d->c, cm, 4);
    cm[3] = 255;
    memcpy(d->m, cm + 4, 4);
    d++;
  }
  size_t k = o.i.size();
  o.i.resize(k + t.i.size());
  uint32_t *to = o.i.data() + k;
  for (uint32_t i : t.i) *to++ = b + i;
}
static void sheet(Mesh &o, int nu, int nv, const std::function<vec3(float, float)> &P,
                  const std::function<vec3(float, float, vec3)> &C) {  // parametric surface over the unit square
  uint32_t b = (uint32_t)o.v.size();
  const float e = .012f;
  for (int j = 0; j <= nv; j++)
    for (int i = 0; i <= nu; i++) {
      float u = (float)i / nu, v = (float)j / nv;
      vec3 p = P(u, v), du = P(u + e, v) - P(u - e, v), dv = P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)), n = cross(dv, du);
      if (len(n) < 1e-9f) n = p;
      vec3 c = C(u, v, p);
      Vtx x;
      x.p = p;
      x.n = norm(n);
      x.uv = {u * .8f, v * .5f};
      x.c[0] = MB::b8(c.x);
      x.c[1] = MB::b8(c.y);
      o.v.push_back(x);
    }
  for (int j = 0; j < nv; j++)
    for (int i = 0; i < nu; i++) {
      uint32_t k = b + j * (nu + 1) + i;
      for (uint32_t q : {k, k + nu + 1, k + nu + 2, k, k + nu + 2, k + 1}) o.i.push_back(q);
    }
}
static float curve(const float (*t)[2], int n, float x) {  // smooth lookup in a table of (x, y)
  if (x <= t[0][0]) return t[0][1];
  for (int i = 1; i < n; i++)
    if (x <= t[i][0]) {
      float h = t[i][0] - t[i - 1][0], u = (x - t[i - 1][0]) / h;
      auto sl = [&](int k) { return k <= 0 || k >= n - 1 ? 0.f : (t[k + 1][1] - t[k - 1][1]) / (t[k + 1][0] - t[k - 1][0]); };
      float a = t[i - 1][1], b = t[i][1], ma = i == 1 ? (b - a) / h : sl(i - 1), mb = i == n - 1 ? (b - a) / h : sl(i), u2 = u * u, u3 = u2 * u;
      return a * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
    }
  return t[n - 1][1];
}
// Skull and face: front, back and side profiles with the features pushed out of them. th = 0 is the nose, y runs chin to crown.
// Above the brow every head is the same, so that hair and hats fit all of them.
struct FaceK {  // how one face departs from the common one; metres, or shares
  float jaw = 0, chin = 0, noseL = 0, noseW = 1, noseH = 1, lip = 1, cheek = 0, bone = 1, ridge = 1, lower = 0, age = 0, gap = 0, wide = 0, soft = 0;  // gap: eyes further apart, wide: the whole face, soft 1: eyes lie less deep
};
static const int FACES = 8;  // of each sex, for the player to choose from; 6 and 7 have the broader noses and fuller lips
static const int HEADS = 40;  // with those of the street; the last eight as 6 and 7
static const FaceK &faceOf(int k, bool fem) {
  static const FaceK T[2][FACES] = {
      {{},
       {.10f, .003f, .002f, 1.05f, 1.10f, .85f, .0015f, .8f, 1.3f, .02f},
       {-.10f, -.002f, -.003f, .92f, 1.12f, .8f, -.0035f, 1.3f, .9f, .05f},
       {.05f, .001f, .001f, 1.12f, .85f, 1.0f, .0050f, .6f, .7f, -.05f},
       {-.05f, .004f, -.005f, .95f, 1.25f, .75f, -.002f, 1.1f, 1.4f, .04f},
       {.12f, 0, .003f, 1.1f, .95f, .9f, .0065f, .5f, 1.f, -.02f},
       {.02f, .001f, .001f, 1.32f, .80f, 1.55f, 0, 1.1f, 1.1f, .01f},
       {-.06f, -.001f, 0, 1.24f, .88f, 1.40f, -.002f, 1.2f, .8f, .02f}},
      {{-.19f, -.003f, .003f, .80f, .70f, 1.30f, .0015f, 1, .10f, -.03f},
       {-.23f, -.002f, .004f, .76f, .66f, 1.15f, 0, 1.3f, .05f, -.01f},
       {-.15f, -.003f, .002f, .84f, .74f, 1.15f, .0040f, .7f, .15f, -.05f},
       {-.21f, -.001f, .001f, .78f, .80f, 1.10f, 0, 1.2f, .15f, .01f},
       {-.17f, -.004f, .005f, .82f, .62f, 1.45f, .0030f, .9f, 0, -.05f},
       {-.12f, -.002f, .002f, .86f, .74f, 1.05f, .0055f, .6f, .20f, -.03f},
       {-.18f, -.002f, .003f, 1.08f, .62f, 1.70f, .0015f, 1.2f, .05f, -.03f},
       {-.20f, -.002f, .002f, 1.00f, .68f, 1.55f, .0005f, 1.3f, .05f, -.01f}}};
  if (k < FACES) return T[fem][k];
  static const std::vector<FaceK> more = [] {
    std::vector<FaceK> v;
    for (int e = 0; e < 2; e++)
      for (int i = FACES; i < HEADS; i++) {
        Rng r(i * 77 + e * 1013 + 5);
        const auto of = [&](float a, float b) { return lerp(a, b, (r.f() + r.f()) * .5f + (r.f() - .5f) * .4f); };
        const bool full = i >= HEADS - 8;
        FaceK k;
        k.jaw = e ? of(-.19f, 0) : of(-.13f, .17f), k.chin = of(-.005f, .006f);
        k.noseL = of(-.006f, .006f), k.noseW = full ? of(1.10f, 1.42f) : e ? of(.64f, .95f) : of(.82f, 1.22f), k.noseH = full ? of(.58f, .90f) : e ? of(.48f, .84f) : of(.78f, 1.38f);
        k.lip = full ? of(1.2f, 1.8f) : e ? of(.85f, 1.6f) : of(.6f, 1.25f), k.cheek = of(-.0045f, .0075f), k.bone = of(.5f, 1.5f);
        k.ridge = e ? of(-.25f, .15f) : of(.45f, 1.45f), k.lower = of(-.08f, .08f);
        k.gap = of(-.0022f, .0024f), k.wide = of(-.055f, .055f), k.soft = 1;
        v.push_back(k);
      }
    return v;
  }();
  return more[fem * (HEADS - FACES) + k - FACES];
}
static vec3 headP(float th, float y, bool face, const FaceK &K = FaceK()) {
  static const float F[][2] = {{-.122f, .046f}, {-.118f, .066f}, {-.110f, .083f}, {-.100f, .0875f}, {-.085f, .0865f}, {-.055f, .0885f}, {-.02f, .0865f},
                               {.015f, .0855f}, {.04f, .0915f},  {.07f, .0905f},  {.10f, .076f},    {.122f, .045f},  {.134f, 0}},
                     B[][2] = {{-.122f, .005f}, {-.10f, .025f}, {-.07f, .054f}, {-.03f, .087f}, {.02f, .104f},
                               {.06f, .107f},   {.09f, .093f},  {.115f, .060f}, {.134f, 0}},
                     Wd[][2] = {{-.122f, .020f}, {-.114f, .033f}, {-.100f, .045f}, {-.08f, .054f}, {-.055f, .0612f}, {-.03f, .0665f}, {-.005f, .0708f},
                                {.02f, .0728f},  {.045f, .0752f}, {.075f, .0735f}, {.1f, .0600f},  {.12f, .0375f},  {.134f, 0}};
  float c = cosf(th), s = sinf(th), p = c > 0 ? .88f : 1.f;
  float x = powf(fabsf(c), p) * (c > 0 ? curve(F, 13, y) : -curve(B, 9, y)), z = sgn(s) * powf(fabsf(s), p) * curve(Wd, 13, y);
  if (!face) return {x, y, z};
  auto g = [](float d, float w) { return expf(-d * d / (w * w)); };
  const float az = fabsf(z), front = smooth(-.2f, .35f, c);
  float dx = 0, dy = 0;
  if (c > 0) {
    dx += (.0050f * K.ridge * g(az - .026f, .022f) + .002f * K.ridge * g(az, .012f)) * g(y - .036f, .0085f);                // brow
    dx -= lerp(.0088f, .0120f, sat(K.ridge * 1.5f)) * (1 - .30f * K.soft) * g(y - .0145f, .0150f) * g(az - .0315f, .0185f) + .0035f * g(y - .013f, .02f) * g(az - .052f, .012f);     // socket, open to the side
    const float ex = (az - .0315f) / .0185f, ey = (y - .0135f) / .0130f, e = 1 - ex * ex - ey * ey;
    if (e > 0) dx += (.0085f - .0020f * K.soft) * sqrtf(e) * smooth(0, .3f, e);  // the ball under its lids
    const float down = sat((.020f - y) / .049f), tip = smooth(-.0465f, -.0385f, y), wd = lerp(.0062f, .0088f, down) * K.noseW;
    dx += (.0240f * K.noseH * powf(down, 1.25f) + .0035f * g(y - .012f, .010f)) * tip * g(az, wd);  // nose
    dx += .0062f * K.noseH * powf(down, 1.5f) * tip * g(az, wd * 1.9f) - .0026f * g(y - .0190f, .0085f) * g(az, .0095f);  // it runs out into the cheeks, and begins in a dent under the brow
    dx += .0026f * g(y + .0260f, .0190f) * g(az - .0370f, .0170f) - .0016f * g(y + .0600f, .0130f) * g(az - .0420f, .0120f);  // cheeks, and the hollow under them
    dx += .0030f * g(y + .0300f, .0085f) * g(az, .0085f * K.noseW);                                // its tip
    dx += .0098f * g(y + .0355f, .0068f) * g(az - .0138f * K.noseW, .0056f);                       // its wings
    dx += .0045f * g(y + .064f, .021f) * g(az, .027f);                                             // teeth behind the lips
    dx += K.lip * (.0036f * g(y + .0595f, .0050f) * g(az, .0165f) + .0046f * g(y + .0730f, .0052f) * g(az, .0145f));
    dx -= .0030f * g(y + .0660f, .0022f) * g(az, .022f) + .0014f * g(y + .0520f, .006f) * g(az, .0035f);  // where they meet; the groove under the nose
    dx -= .0046f * g(y + .0885f, .0065f) * g(az, .021f);
    dx += (.0055f + K.chin) * g(y + .1055f, .0110f) * g(az, .0180f);
    dx += .0035f * K.bone * g(y + .008f, .0150f) * g(az - .050f, .0140f) + K.cheek * g(y + .045f, .024f) * g(az - .042f, .020f);
    dx -= .0020f * (1 + K.age) * g(az - lerp(.021f, .031f, sat((-.036f - y) / .026f)), .0035f) * smooth(-.030f, -.040f, y) * smooth(-.072f, -.056f, y);
    dy += K.noseL * g(y + .036f, .012f) * g(az, .018f);
  }
  const float low = smooth(-.012f, -.088f, y);
  z *= 1 + K.jaw * low * front + K.cheek * 5.f * g(y + .045f, .03f) + .02f * K.bone * g(y + .006f, .018f);
  if (y < -.045f) dy += (y + .045f) * K.lower;
  if (K.soft > 0) z *= 1 + K.wide * smooth(.055f, .01f, y) * front, z += sgn(z) * K.gap * g(az - .0315f, .020f) * g(y - .012f, .026f) * front;
  return {x + dx, y + dy, z};
}
// Every face shape at three levels. The features are painted by the shader (id 18 in FS_SCENE), so uv is a place on the common face: metres from the
// middle over the cheek to the back, and height. Colour b and a: where a full beard and a goatee grow.
static float beardAt(float x, float y, bool goat) {
  if (goat) return smooth(.036f, .024f, x) * smooth(-.041f, -.050f, y) * smooth(.9f, 1.25f, sqrtf(x * x / 6.5e-4f + (y + .068f) * (y + .068f) / 1.56e-4f));
  const float top = x < .034f ? -.047f : lerp(-.050f, .004f, smooth(.034f, .078f, x));
  return smooth(top + .003f, top - .012f, y) * smooth(.9f, 1.25f, sqrtf(x * x / 6.5e-4f + (y + .068f) * (y + .068f) / 1.56e-4f)) * smooth(.112f, .094f, x);
}
static const Mesh &headMesh(int q, bool fem, int k) {
  static Mesh M[2][HEADS][3];
  Mesh &o = M[fem][k][q];
  if (!o.v.empty()) return o;
  static const float Y1[] = {-.122f, -.1175f, -.108f, -.098f, -.0885f, -.0800f, -.0730f, -.066f, -.0590f, -.052f, -.0465f, -.0425f,
                             -.0385f, -.034f, -.028f, -.020f, -.010f, 0, .0050f, .0095f, .0140f, .0185f, .0230f, .029f, .036f, .044f, .056f, .072f, .088f, .103f, .116f, .126f, .1315f, .134f},
                     Y0[] = {-.122f, -.112f, -.090f, -.074f, -.058f, -.044f, -.034f, -.018f, .0135f, .034f, .060f, .100f, .134f},
                     Z1[] = {0, .0042f, .0085f, .0128f, .0172f, .0215f, .0265f, .0315f, .0365f, .0415f, .047f, .053f, .060f, .0665f}, Z0[] = {0, .010f, .021f, .0315f, .046f, .062f};
  std::vector<float> ys, zs;
  auto fill = [&](std::vector<float> &v, const float *t, int n) {
    for (int i = 0; i < n; i++) {
      if (q == 2 && i) v.push_back((t[i - 1] + t[i]) * .5f);
      v.push_back(t[i]);
    }
  };
  q ? fill(ys, Y1, 34) : fill(ys, Y0, 13);
  q ? fill(zs, Z1, 14) : fill(zs, Z0, 6);
  for (float &z : zs) z = asinf(std::min(1.f, powf(z / .073f, 1 / .88f)));
  if (q) for (float a : {1.42f, 1.75f, 2.2f, 2.65f, PI}) zs.push_back(a);
  else for (float a : {1.7f, 2.35f, PI}) zs.push_back(a);
  std::vector<float> th;
  for (size_t i = zs.size(); i-- > 1;) th.push_back(-zs[i]);
  th.insert(th.end(), zs.begin(), zs.end());
  const FaceK &K = faceOf(k, fem);
  const int nu = (int)th.size(), nv = (int)ys.size();
  const float e = q == 2 ? .0012f : q ? .0020f : .004f;
  for (float y : ys)
    for (float t : th) {
      const float et = e / .075f, y1 = std::min(.1335f, y + e), y0 = std::max(-.122f, y - e);
      vec3 p = headP(t, y, true, K), c = headP(t, y, false), n = cross(headP(t, y1, true, K) - headP(t, y0, true, K), headP(t + et, y, true, K) - headP(t - et, y, true, K));
      n = y > .13f ? vec3{0, 1, 0} : norm(n);
      if (dot(n, vec3{p.x, p.y * .3f, p.z}) < 0) n = -n;
      const float x = fabsf(c.z) + std::max(0.f, -c.x);
      Vtx v;
      v.p = p;
      v.n = n;
      v.uv = {t < 0 ? -x : x, y};
      v.c[0] = C_FACE;
      v.c[1] = 180;
      v.c[2] = MB::b8(beardAt(x, y, false));
      v.c[3] = MB::b8(beardAt(x, y, true));
      o.v.push_back(v);
    }
  for (int j = 0; j + 1 < nv; j++)
    for (int i = 0; i + 1 < nu; i++) {
      const uint32_t b = j * nu + i, u = nu;
      for (uint32_t w : {b, b + u, b + u + 1, b, b + u + 1, b + 1}) o.i.push_back(w);
    }
  // ears: a shell with a rolled rim, a ridge inside it and a hollow; tilted back and standing off the head
  const int na = q == 2 ? 26 : q ? 13 : 6, nr = q == 2 ? 9 : q ? 5 : 2;
  for (float sd : {-1.f, 1.f}) {
    const uint32_t b0 = (uint32_t)o.v.size();
    auto P = [&](float r, float a) {
      const float ca = cosf(a), sa = sinf(a), wide = sa > 0 ? .0175f : lerp(.0175f, .0095f, -sa), rr = std::min(r, 1.f);
      float x = ca * wide * rr, y = (sa > 0 ? .0300f : .0310f) * sa * rr, up = .0045f + .0095f * rr * smooth(.9f, -.9f, ca);  // off the head, more at the back
      if (nr > 2) up += .0040f * expf(-powf((rr - .93f) / .10f, 2)) * smooth(-1.1f, -.2f, sa) - .0035f * expf(-powf((rr - .74f) / .10f, 2)) * smooth(-.7f, .2f, sa) +
            .0022f * expf(-powf((rr - .55f) / .12f, 2)) - .0085f * smooth(.5f, .05f, rr);
      if (r > 1) up -= .012f * (r - 1) / .2f, x *= .90f, y *= .95f;
      const float bk = -.22f;  // lean
      return vec3{-.0075f + x * cosf(bk) + y * sinf(bk), .000f - x * sinf(bk) + y * cosf(bk), sd * (.0700f + up)};
    };
    for (int j = 0; j <= nr; j++)
      for (int i = 0; i <= na; i++) {
        const float r = nr > 2 ? j == nr ? 1.2f : (float)j / (nr - 1) : j == nr ? 1.2f : j ? 1.f : 0, a = TAU * i / na;
        vec3 p = P(r, a), n = cross(P(r, a + .05f) - P(r, a - .05f), P(r + .02f, a) - P(std::max(0.f, r - .02f), a));
        n = len(n) > 1e-12f ? norm(n) : vec3{0, 0, sd};
        if (n.z * sd < 0 && r <= 1) n = -n;
        Vtx v;
        v.p = p, v.n = n, v.uv = {p.x, p.y};
        v.c[0] = C_EAR;
        v.c[1] = (uint8_t)(180 * (r < .4f ? .55f : r > 1 ? .7f : r > .66f && r < .8f ? .80f : 1));
        v.c[2] = v.c[3] = 0;
        o.v.push_back(v);
      }
    for (int j = 0; j < nr; j++)
      for (int i = 0; i < na; i++) {
        const uint32_t k = b0 + j * (na + 1) + i, w = na + 1;
        for (uint32_t t : {k, k + w, k + w + 1, k, k + w + 1, k + 1}) o.i.push_back(t);
      }
  }
  return o;
}
static void warmHeads(int i) {  // one of HEADS * 4 to be worked out before anybody is in sight
  headMesh(i & 1, i >> 1 & 1, i >> 2);  // far and near
}
static vec3 headOff(vec3 p, float t) { return p + norm(p - vec3{-.008f, std::min(p.y, .02f), 0}) * t; }
static const int HAIRS = 15;
static const Mesh &hairMesh(int type, bool hat, bool lo, int fringe = 0) {  // fringe, of women: 1 straight over the brow, 2 swept to one side, 3 combed back
  static Mesh M[HAIRS][2][2][4];
  if (type >= HAIRS) type = type == 17 ? 4 : type == 20 ? 9 : type == 21 ? 2 : type == 22 ? 3 : type == 23 ? 11 : type >= 18 ? 0 : 5;  // nearest cut in the old mesh set
  Mesh &o = M[type][hat][lo][fringe];
  if (!o.v.empty()) return o;
  MB b(&o);
  static const float HL[][2] = {{0, .083f},      {.45f, .080f},  {.75f, .062f},  {.98f, .040f},   {1.18f, .012f},  {1.33f, -.016f},
                                {1.50f, -.012f}, {1.64f, .032f}, {1.90f, .030f}, {2.12f, -.012f}, {2.45f, -.056f}, {3.15f, -.072f}};
  const bool longs = type == 1 || type == 5 || type == 14, curls = type == 2 || type == 13;
  int nu = lo ? 12 : curls ? 44 : 38, nv = lo ? 5 : curls ? 12 : 10;
  //                        short  long    afro   shaved tail   bob    spiky  rows   reced. bun    mohawk parted up     curly  wavy
  static const float SIDE[] = {.0055f, .008f, .046f, .0015f, .004f, .009f, .006f, .005f, .006f, .004f, .0015f, .006f, .0035f, .012f, .010f},
                     TOP[] = {.017f, .013f, .060f, .0015f, .007f, .016f, .012f, .007f, .004f, .007f, .0015f, .024f, .020f, .027f, .016f};
  float top = type == 8 ? .070f : .1335f;
  auto wave = [](float a, float k) { return sinf(a * k) * .6f + sinf(a * k * 1.73f + 2) * .4f; };
  auto lump = [](vec3 p, float k) { return sinf(p.x * k + 1) * sinf(p.y * k * 1.1f) * sinf(p.z * k * .9f + 2); };
  const bool fine = !lo && type != 3 && type != 10;  // near by it is made of locks, over a shell that is seen between them only
  // Locks: strips that lie on a surface, wider than thick, each a shade of its own. uv.y from 8 on tells the shader, which frays them towards the tip.
  const auto locks = [&](const std::function<vec3(float, float)> &on, bool hangs) {
    Rng r(type * 31 + hat + fringe * 977 + hangs * 7);
    const auto out = [](vec3 p) { return norm(p - vec3{-.010f, std::min(p.y, .02f), 0}); };
    const auto strip = [&](const vec3 *P, const vec3 *N, int n, float wide, float shade, float u0) {
      const uint32_t k = (uint32_t)o.v.size();
      for (int i = 0; i < n; i++) {
        const float t = (float)i / (n - 1), w = wide * (t < .25f ? lerp(.7f, 1.f, t * 4) : lerp(1.f, .16f, powf((t - .25f) / .75f, 1.4f)));
        const vec3 d = P[std::min(i + 1, n - 1)] - P[std::max(i - 1, 0)], sd = norm(cross(N[i], d));
        for (float e : {-1.f, 1.f}) {
          Vtx x;
          x.p = P[i] + sd * (e * w), x.n = norm(N[i] + sd * (e * .55f)), x.uv = {u0 + e * wide * 1.6f, 8 + t};
          const vec3 q = slot(C_HAIR, shade * lerp(.80f, 1.05f, smooth(0, .5f, t)));
          x.c[0] = MB::b8(q.x), x.c[1] = MB::b8(q.y);
          o.v.push_back(x);
        }
      }
      for (int i = 0; i + 1 < n; i++)
        for (uint32_t t : {k + i * 2, k + i * 2 + 1, k + i * 2 + 3, k + i * 2, k + i * 2 + 3, k + i * 2 + 2}) o.i.push_back(t);
    };
    if (hangs) {
      for (int row = 0; row < 3; row++)
        for (int i = 0; i < 24; i++) {
          const float u = (i + r.f()) / 24, v0 = row * .24f + r.r(0, .12f), v1 = std::min(1.f, v0 + r.r(.62f, .80f)), lift = .0015f + .0022f * (2 - row) + r.r(0, .0025f), sway = r.r(-.02f, .02f), more = row ? r.r(0, .05f) : 0;
          vec3 P[9], N[9];
          for (int k = 0; k < 9; k++) {
            const float t = k / 8.f;
            const vec3 q = on(sat(u + sway * t * t), lerp(v0, v1, t));
            N[k] = norm(vec3{q.x + .035f, 0, q.z}), P[k] = q + N[k] * (lift * smooth(0, .3f, t)) - vec3{0, more * t * t, 0};
          }
          for (int pass = 0; pass < 2; pass++) {  // no kinks: hair is springy
            vec3 was = P[0];
            for (int k = 1; k < 8; k++) {
              const vec3 now = P[k];
              P[k] = lerp(now, (was + P[k + 1]) * .5f, .6f), was = now;
            }
          }
          strip(P, N, 9, r.r(.0060f, .0095f), r.r(.80f, 1.14f), r.f());
        }
      return;
    }
    const float V[] = {0, .10f, .22f, .36f, .52f, .70f, .88f};
    const int rows = type == 8 ? 5 : 7;
    for (int j = 0; j < rows; j++) {
      float round = 0;
      for (int i = 0; i < 16; i++) round += len(on((i + 1) / 16.f, V[j]) - on(i / 16.f, V[j]));
      const int n = std::max(5, (int)(round / (curls ? .0125f : hat ? .024f : .0130f)));
      if (hat && j > 1) break;
      for (int i = 0; i < n; i++) {
        const float u = fmodf((i + r.f() * .9f + j * .37f) / n, 1.f), v = std::min(.97f, V[j] + r.r(0, .10f)), th = u * TAU - PI, a = fabsf(th), front = smooth(1.15f, .75f, a), s = th < 0 ? -1.f : 1.f;
        const vec3 q = on(u, v);
        const float top = smooth(.055f, .10f, q.y);
        float du = r.r(-.014f, .014f), dv = -r.r(.26f, .42f), up = .0015f, tip = r.r(.0005f, .0040f), wd = r.r(.0056f, .0088f);
        if (type == 0) du += .040f * front, tip += .006f * front * r.f(), up += .005f * front * top;
        if (type == 11) {  // over from the parting
          const float to = q.z < .034f ? -1.f : 1.f;
          du += to * .085f * front * top, dv *= lerp(1.f, .55f, front * top), up += .006f * front * top;
        }
        if (type == 12 || type == 6) {  // up from the forehead
          const float k = std::max(front, .5f * top);
          dv = lerp(dv, r.r(.14f, .26f), k > .3f ? 1.f : 0.f), up += .006f * k, tip += (type == 6 ? .020f : .012f) * k * r.r(.5f, 1.f), wd *= .85f;
        }
        if (longs || type == 5) dv *= 1.25f, du += s * .035f * top * (fringe == 0) + (fringe == 2 ? .05f * front : 0);
        if (type == 4 || type == 9 || fringe == 3) dv = lerp(-.05f, .22f, std::max(front, top)), du = s * r.r(.05f, .09f), tip = .0008f, up = .001f;  // to the back, where it is tied
        if (type == 8) dv = -.24f, du = s * .03f;
        if (curls) dv = r.r(-.12f, .06f), du = r.r(-.03f, .03f), wd = r.r(.0034f, .0052f);
        if (hat) dv = std::min(dv, -.06f), up = .0006f, tip = .0010f;  // pressed down
        vec3 P[5], N[5];
        if (a < 2.1f) dv = std::max(dv, -v - (fringe == 1 && front > .5f ? .04f : .09f));  // it does not hang over the face
        const float v1 = v + dv, below = std::min(0.f, v1);
        const float ca = r.r(0, TAU), cr = curls ? r.r(.004f, type == 2 ? .009f : .012f) : 0;
        for (int k = 0; k < 5; k++) {
          const float t = k / 4.f, vv = lerp(v, v1, t);
          const vec3 b0 = on(u + du * t - floorf(u + du * t), clampf(vv, 0, .995f));
          N[k] = out(b0);
          P[k] = b0 + N[k] * (up * sinf(PI * std::min(1.f, t * 1.1f)) + tip * t * t + .0010f) + vec3{0, below * (vv < 0 ? sat((vv / v1)) : 0) * .10f, 0};
          if (cr > 0) {  // a turn or so of a spiral
            const vec3 e = norm(cross(N[k], vec3{0, 1, 0} + N[k] * .1f)), f = cross(N[k], e);
            P[k] += (e * cosf(ca + t * 3.2f) + f * sinf(ca + t * 3.2f)) * cr + N[k] * (cr * (.4f + .6f * sinf(ca * 2 + t * 3)));
          }
        }
        strip(P, N, 5, wd, r.r(.86f, 1.12f), r.f());
      }
    }
  };
  const auto shell = [=](float u, float v) {
        float th = u * TAU - PI, a = fabsf(wrapPi(th));
        float y0 = curve(HL, 12, a) + (type == 3 || type == 10 ? 0 : .0025f * wave(th, 13) + .0015f * wave(th + 1, 29));
        if (type == 8) y0 = std::min(y0, .062f);
        const float over = fringe && fringe < 3 ? smooth(1.12f, .86f, a) : 0;
        if (fringe == 1) y0 = lerp(y0, .047f + .0022f * wave(th, 23), over);
        if (fringe == 2) y0 = lerp(y0, lerp(.086f, .040f, smooth(-.62f, .85f, th)), over);
        if (fringe == 3) y0 += .007f * smooth(1.25f, .5f, a) - .006f * expf(-a * a / .03f);
        float y = lerp(y0, std::max(top, y0), 1 - powf(1 - v, 1.5f));
        const vec3 q = headP(th, y, false);
        const float up = smooth(.045f, .112f, y), in = smooth(-.01f, longs ? .16f : .26f, v), fr = smooth(-.02f, .08f, q.x);
        float t = lerp(SIDE[type], TOP[type], up);
        if (type == 11) t += .012f * fr * up - .016f * expf(-powf((q.z - .034f) / .007f, 2)) * smooth(-.07f, -.02f, q.x);  // combed over from a parting
        if (type == 12) t += .020f * fr * smooth(.06f, .10f, y) * (1 + .25f * wave(q.z * 40, 3));
        if (longs && fringe != 1 && fringe != 3) t -= (TOP[type] - .003f) * expf(-powf((q.z - (fringe == 2 ? -.030f : type == 5 ? .022f : 0)) / .006f, 2)) * smooth(-.09f, -.04f, q.x);
        t = t * in + over * .0065f * smooth(0, .06f, v) * smooth(.6f, .2f, v) + (fringe == 3 ? .006f * smooth(.02f, .25f, v) * fr : 0);
        if (hat)
          t = type == 2 ? .034f * smooth(.05f, -.01f, y) * in : std::min(t, .006f);
        else if (curls)
          t *= 1 + (type == 2 ? .10f : .42f) * lump(q, type == 2 ? 150 : 210);
        else if (type == 6)
          t += .020f * smooth(.25f, .7f, v) * powf(fabsf(sinf(th * 5.5f + v * 2)), 2);
        else if (type == 7)
          t += .004f * cosf(q.z * 330) * in;
        else if (type != 3 && type != 10)
          t *= 1 + .16f * wave(th + v * .6f, 9) + .07f * wave(th - v * .4f, 21);
        if (type == 8) t = t * smooth(1, .75f, v) - .022f * smooth(1.30f, 1.02f, a);
        return headOff(q, t - .005f * smooth(.10f, 0, v));
      };
  sheet(
      o, nu, nv, [=](float u, float v) {
        const vec3 p = shell(u, v);
        return fine && type != 7 ? p - norm(p - vec3{-.008f, std::min(p.y, .02f), 0}) * (curls ? .004f : .0025f) : p;
      },
      [=](float u, float v, vec3) {
        float s = type == 7 ? 1 : .92f + .10f * wave(u * TAU, 11) + .06f * v;
        const vec3 q = headP(u * TAU - PI, .11f, false);
        if (type == 11 || (longs && fringe != 1 && fringe != 3)) s *= 1 - .45f * expf(-powf((q.z - (type == 11 ? .034f : fringe == 2 ? -.030f : type == 5 ? .022f : 0)) / .007f, 2)) * smooth(.35f, .8f, v) * smooth(-.08f, -.02f, q.x);  // the parting
        if (fine && type != 7) s *= .66f;
        return slot(type == 6 && v > .45f && fabsf(sinf((u * TAU - PI) * 5.5f + v * 2)) > .55f ? C_TIP : C_HAIR, s);
      });
  if (fine && type != 7) locks(shell, false);
  if (longs) {
    const float bot = type == 1 ? -.245f : type == 14 ? -.185f : -.088f, w = type == 14 ? .010f : .0025f;
    const auto hang = [=](float u, float v) {
          const float a = lerp(1.06f, TAU - 1.06f, u), back = fabsf(wrapPi(a - PI)), lock = wave(a, 11),
                      y = lerp(hat ? .04f : .085f, bot + .018f * lock * (type != 5), v), k = smooth(-.02f, -.10f, y);
          vec3 p = headOff(headP(a, std::max(y, -.045f), false), .012f + .0030f * lock + .0015f * wave(a, 27));
          const float tuck = type == 5 ? .010f * smooth(.75f, 1, v) : 0;  // a bob turns in at its end
          vec3 q{-.045f + cosf(a) * (type == 5 ? .068f - tuck : .080f + .02f * smooth(-.12f, -.24f, y)), y, sinf(a) * (type == 5 ? .088f - tuck : .090f)};
          p = lerp({p.x, y, p.z}, q, k);
          p.y += .03f * smooth(1.f, 1.9f, back) * v;
          const float r = (w * sinf(v * 11 + a * 3) + .0040f * lock) * v;  // locks part from each other further down
          return p + vec3{cosf(a) * r, 0, sinf(a) * r};
        };
    sheet(
        o, lo ? 12 : 44, lo ? 4 : 12, hang,
        [=](float u, float v, vec3) { return slot(C_HAIR, (fine ? .70f : 1.f) * (.90f + .12f * wave(u * 5, 9) - .08f * v)); });
    if (fine) locks(hang, true);
  }
  if (type == 4) {
    Ring g[] = {
        {{-.098f, .050f, 0}, {0, .014f, 0}, {0, 0, .014f}, slot(C_TRIM)},           {{-.118f, .052f, 0}, {.006f, .020f, 0}, {0, 0, .022f}, slot(C_HAIR)},
        {{-.145f, .020f, 0}, {.020f, .010f, 0}, {0, 0, .026f}, slot(C_HAIR, 1.1f)}, {{-.150f, -.045f, 0}, {.021f, 0, 0}, {0, 0, .025f}, slot(C_HAIR)},
        {{-.140f, -.11f, 0}, {.014f, 0, 0}, {0, 0, .017f}, slot(C_HAIR, .9f)},      {{-.133f, -.15f, 0}, {.003f, 0, 0}, {0, 0, .004f}, slot(C_HAIR, .8f)}};
    b.loft(g, 6, lo ? 6 : 12);
  }
  if (type == 9) {
    b.st = S(slot(C_HAIR, 1.05f));
    b.ball({-.118f, .062f, 0}, {.034f, .036f, .038f}, lo ? 7 : 14, lo ? 5 : 9);
  }
  if (type == 10) {  // a mohawk: spikes in a row from the forehead to the neck
    const int n = lo ? 5 : 9;
    for (int i = 0; i < n; i++) {
      const float a = lerp(-.75f, 2.25f, i / (n - 1.f)), h = lerp(.075f, .045f, fabsf(i / (n - 1.f) - .35f) * 1.5f);  // from the top, back over the head
      const vec3 d{-sinf(a), cosf(a), 0}, t{cosf(a), sinf(a), 0}, o = vec3{-.010f, .020f, 0} + vec3{d.x * .100f, d.y * .112f, 0};
      Ring g[] = {{o - d * .02f, t * .022f, {0, 0, .015f}, slot(C_HAIR, .8f)}, {o + d * (h * .5f), t * .017f, {0, 0, .010f}, slot(C_HAIR)}, {o + d * h, t * .003f, {0, 0, .002f}, slot(C_TIP)}};
      b.loft(g, 3, lo ? 5 : 8);
    }
  }
  return o;
}
static const Mesh &hatMesh(int type, int q) {
  static Mesh M[12][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  int nu = q == 2 ? 56 : q ? 28 : 12;
  auto rim = [](float th, float y, float t) {
    vec3 p = headP(th, std::min(y, .060f), false);
    return headOff({p.x, 0, p.z}, t) + vec3{0, y, 0};
  };
  // crown profile: rows of (height, offset from the skull, scale toward the crown, slot, shade)
  struct Row {
    float y, t, k;
    int c;
    float s;
  };
  auto crown = [&](const Row *r, int n, float tilt, float back, float rib) {
    sheet(
        o, nu, n - 1,
        [=](float u, float v) {
          float x = v * (n - 1);
          int i = std::min(n - 2, (int)x);
          float f = x - i;
          float th = u * TAU, y = lerp(r[i].y, r[i + 1].y, f), t = lerp(r[i].t, r[i + 1].t, f), k = lerp(r[i].k, r[i + 1].k, f);
          vec3 p = rim(th, y, t + rib * cosf(th * 28) * (k > .3f));
          return vec3{p.x * k - back * (1 - k), y + p.x * tilt * k, p.z * k};
        },
        [=](float, float v, vec3) {
          const Row &w = r[std::min(n - 1, (int)(v * (n - 1) + .5f))];
          return slot(w.c, w.s);
        });
  };
  if (type == 1) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT, .5f},      {.030f, .011f, 1, C_HAT, .84f},     {.044f, .0155f, 1, C_HAT, .96f},
                            {.064f, .0155f, 1, C_HAT, 1},       {.076f, .011f, 1, C_HAT, .60f},     {.081f, .009f, 1, C_HAT, .9f},
                            {.102f, .012f, .98f, C_HAT, 1},     {.128f, .012f, .88f, C_HAT, 1.02f}, {.152f, .012f, .68f, C_HAT, 1.05f},
                            {.169f, .012f, .38f, C_HAT, 1.05f}, {.175f, .012f, 0, C_HAT, .9f}};
    crown(r, 11, .24f, .040f, q == 2 ? .0020f : 0);
  }
  if (type == 2) {
    static const Row r[] = {{.034f, .004f, 1, C_HAT, .5f},      {.034f, .009f, 1, C_HAT, .9f},      {.075f, .012f, 1, C_HAT, 1},
                            {.108f, .013f, .92f, C_HAT, 1.02f}, {.135f, .013f, .74f, C_HAT, 1.04f}, {.152f, .013f, .44f, C_HAT, 1.04f},
                            {.158f, .013f, 0, C_HAT, 1.04f}};
    crown(r, 7, .10f, 0, 0);
    b.st = S(slot(C_HAT2));
    b.ball({0, .158f, 0}, {.007f, .005f, .007f}, 6, 4);
    for (float d : {0.f, -.004f})
      sheet(
          o, q ? 14 : 6, q ? 4 : 2,
          [=](float u, float v) {
            float a = (u - .5f) * 2.0f;
            vec3 p = rim(a, .040f, .010f);
            float s = sinf(a);
            const float open = powf(std::max(0.f, 1 - s * s * 1.41f), .40f);  // round at the corners
            return vec3{p.x + .080f * v * open, .052f + d - .0105f * s * s - (.030f * s * s * v + .012f * v * v) * open, p.z * (1 + .04f * v)};
          },
          [=](float, float, vec3) { return slot(C_HAT2, d < 0 ? .55f : 1); });
  }
  if (type == 3) {
    static const Row r[] = {{.028f, .056f, 1, C_HAT, .80f},     {.030f, .058f, 1, C_HAT, .95f}, {.046f, .034f, 1, C_HAT, .92f},
                            {.058f, .013f, 1, C_HAT, .75f},     {.090f, .013f, .98f, C_HAT, 1}, {.132f, .012f, .88f, C_HAT, 1.02f},
                            {.146f, .012f, .70f, C_HAT, 1.05f}, {.148f, .012f, 0, C_HAT, 1.05f}};
    crown(r, 8, .04f, 0, 0);
  }
  if (type == 4) {
    static const Row r[] = {{.050f, .062f, 1, C_HAT, .7f},  {.053f, .066f, 1, C_HAT, 1},        {.046f, .036f, 1, C_HAT, .95f},
                            {.044f, .012f, 1, C_HAT2, .7f}, {.068f, .012f, 1, C_HAT2, 1},       {.072f, .013f, 1, C_HAT, .95f},
                            {.125f, .010f, .92f, C_HAT, 1}, {.160f, .006f, .76f, C_HAT, 1.03f}, {.150f, .002f, .30f, C_HAT, .85f},
                            {.146f, 0, 0, C_HAT, .8f}};
    crown(r, 10, .05f, 0, 0);
  }
  if (type == 6) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT2, .7f},     {.032f, .011f, 1, C_HAT2, 1},      {.066f, .013f, 1, C_HAT2, 1.2f},
                            {.068f, .013f, 1, C_HAT, .9f},      {.094f, .027f, 1, C_HAT, 1},       {.112f, .040f, 1, C_HAT, 1.05f},
                            {.122f, .038f, .96f, C_HAT, 1.05f}, {.128f, .020f, .70f, C_HAT, 1.0f}, {.126f, .010f, 0, C_HAT, 1}};
    crown(r, 9, .16f, 0, 0);
    for (float d : {0.f, -.004f})
      sheet(
          o, q ? 14 : 6, q ? 4 : 2,
          [=](float u, float v) {
            float a = (u - .5f) * 1.9f;
            vec3 p = rim(a, .036f, .010f);
            float e = sinf(a), out = .058f * v * sqrtf(std::max(0.f, 1 - e * e * .75f));
            return vec3{p.x + out, .046f + d - .018f * e * e - .026f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT2, d < 0 ? .6f : 1.6f); });
    if (q) {
      b.st = S(slot(C_TRIM));
      b.ball({.118f, .092f, 0}, {.006f, .017f, .014f}, 8, 6);
    }
  }
  if (type == 7) {
    static const Row r[] = {{.030f, .030f, 1, C_HAT, .7f},      {.032f, .038f, 1, C_HAT, .95f}, {.044f, .024f, 1, C_HAT, .92f},
                            {.070f, .024f, 1, C_HAT, 1},        {.105f, .024f, .95f, C_HAT, 1}, {.140f, .022f, .78f, C_HAT, 1.02f},
                            {.163f, .020f, .48f, C_HAT, 1.05f}, {.172f, .020f, 0, C_HAT, 1.05f}};
    crown(r, 8, .06f, 0, 0);
    if (q) {
      b.st = S(slot(C_HAT, 1.06f));
      for (float z : {-.022f, 0.f, .022f}) {
        Ring g[7];
        for (int i = 0; i < 7; i++) {
          float a = lerp(.55f, 2.6f, i / 6.f);
          g[i] = {{.122f * cosf(a), .064f + .112f * sinf(a), z}, {0, 0, .005f}, vec3{cosf(a), sinf(a), 0} * .005f, slot(C_HAT, 1.06f)};
        }
        b.loft(g, 7, 5);
      }
      sheet(
          o, 12, 2,
          [=](float u, float v) {
            float a = (u - .5f) * 1.7f;
            vec3 p = rim(a, .034f, .034f);
            return vec3{p.x + .030f * v * cosf(a), .036f - .008f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT, .97f); });
    }
  }
  if (type == 11) {  // a fire fighter's: a hard shell with a comb, the brim long behind
    static const Row r[] = {{.030f, .030f, 1, C_HAT, .55f},     {.033f, .046f, 1, C_HAT, .90f}, {.046f, .026f, 1, C_HAT, .92f},
                            {.074f, .026f, 1, C_HAT, 1},        {.112f, .025f, .94f, C_HAT, 1}, {.146f, .023f, .76f, C_HAT, 1.02f},
                            {.168f, .021f, .46f, C_HAT, 1.05f}, {.176f, .021f, 0, C_HAT, 1.05f}};
    crown(r, 8, .16f, 0, 0);
    if (q) {
      Ring g[9];
      for (int i = 0; i < 9; i++) {
        const float a = lerp(.45f, 2.75f, i / 8.f);
        g[i] = {{.126f * cosf(a), .064f + .124f * sinf(a), 0}, {0, 0, .011f}, vec3{cosf(a), sinf(a), 0} * .010f, slot(C_HAT, 1.06f)};
      }
      b.loft(g, 9, 6);
      sheet(
          o, 16, 3,
          [=](float u, float v) {
            const float a = PI + (u - .5f) * 2.3f;
            const vec3 p = rim(a, .034f, .034f);
            return vec3{p.x + .062f * v * cosf(a) * (1 - .5f * fabsf(u - .5f) * 2), .030f - .030f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT, .95f); });
      b.st = S(slot(C_HAT2)), b.box({.128f, .094f, 0}, {.006f, .034f, .026f});  // the shield in front, nothing on it
    }
  }
  if (type == 8) {
    static const Row r[] = {{.030f, .004f, 1, C_HAT, .7f}, {.030f, .012f, 1, C_HAT, .95f}, {.085f, .014f, 1, C_HAT, .98f}, {.094f, .020f, 1, C_HAT, .85f},
                            {.135f, .040f, 1, C_HAT, 1},   {.175f, .042f, .98f, C_HAT, 1}, {.198f, .030f, .80f, C_HAT, 1}, {.205f, .010f, 0, C_HAT, .95f}};
    crown(r, 8, .05f, .006f, q ? .004f : 0);
  }
  if (type == 9) {  // a head scarf: close round the face, soft over the crown, in under the chin. What lies round the neck is drawn with the body
    const int nu_ = q == 2 ? 40 : q ? 28 : 12;
    sheet(
        o, nu_, q ? 9 : 5,
        [=](float u, float v) {
          v = powf(v, 1.5f);  // closer rows at the face
          const float a = u * TAU, sa = sinf(a), ca = cosf(a), y0 = -.022f + (sa > 0 ? .080f : .100f) * sa, z0 = .0600f * ca;
          const vec3 side = headP(PI / 2, y0, false);
          const float c = sqrtf(std::max(.02f, 1 - z0 * z0 / (side.z * side.z + 1e-6f)));
          vec3 e{headP(0, y0, false).x * powf(c, .9f) + .003f, y0, z0};  // the edge lies on the face
          const float psi = lerp(lerp(1.08f, .70f, smooth(0, .8f, sa)), PI, v), sp = sinf(psi), low = sat(-sa), k = 1 + .10f * sinf(a * 5 + v * 6) * v * (1 - v);
          const vec3 b{-.012f + cosf(psi) * .130f * k, -.004f + sa * sp * (sa > 0 ? .152f : .165f) * k, ca * sp * .101f * k};
          vec3 p = lerp(e, b, smooth(0, .16f, v));
          if (v > 0 && p.y > -.09f && p.y < .125f) {  // nowhere inside the head
            const float x = p.x / fabsf(headP(p.x > 0 ? 0 : PI, p.y, false).x), z = p.z / headP(PI / 2, p.y, false).z, m = hypotf(x, z), least = 1.09f + .05f * smooth(0, .2f, v);
            if (m < least && m > .01f) p.x *= least / m, p.z *= least / m;
          }
          return p;
        },
        [=](float, float v, vec3) { return slot(C_HAT, v < .03f ? .72f : 1); });
  }
  if (type == 10)  // a turban: down over the tops of the ears, open in a point high over the brow where one side lies on the other
    sheet(
        o, q == 2 ? 56 : q ? 40 : 12, q ? 10 : 5,
        [=](float u, float v) {
          static const float T[][2] = {{0, .002f}, {.07f, .012f}, {.22f, .021f}, {.45f, .029f}, {.64f, .029f}, {.82f, .020f}, {1, .010f}}, S[][2] = {{0, 1}, {.45f, 1}, {.64f, .95f}, {.80f, .78f}, {.92f, .47f}, {1, 0}};
          const float th = u * TAU, w = wrapPi(th), a = fabsf(w - .05f), rim = .008f + .070f * powf(sat(1 - a / 1.25f), 1.15f) - .022f * smooth(1.8f, PI, a), y = lerp(rim, .196f, 1 - powf(1 - v, 1.35f)),
                      side = smooth(.4f, 1.4f, a) * smooth(2.7f, 1.8f, a), front = smooth(1.5f, .5f, a) * smooth(1.f, .6f, v), lap = .0065f * smooth(-.07f, .07f, w - .05f + .30f * v) * front;
          const vec3 p = headOff(headP(th, std::min(y, .058f), false), curve(T, 7, v) * (1 + .10f * side) + lap * smooth(0, .08f, v) + .0022f * sinf(th * 3 + v * 5 + .6f) * smooth(0, .3f, v));
          const float k = curve(S, 6, v);
          return vec3{p.x * k - .010f * (1 - k), y + p.x * .10f * k + .004f * sinf(th + .9f) * v * k, p.z * k};
        },
        [=](float, float v, vec3) { return slot(C_HAT, v < .03f ? .6f : 1); });
  if (type == 5)
    sheet(
        o, q ? 22 : 10, q ? 9 : 5,
        [=](float u, float v) {
          float f = (u - .5f) * 4.7f, x = lerp(.082f, -.150f, v),
                k = v < .3f ? lerp(.94f, 1.06f, sinf(v / .3f * PI / 2)) : 1.06f * sqrtf(std::max(0.f, 1 - powf((v - .3f) / .7f, 2.4f)));
          float low = smooth(.30f, .5f, fabsf(u - .5f));
          return vec3{x + .02f * cosf(f) - low * .035f * (1 - v), .005f + cosf(f) * .148f * k - low * .035f, sinf(f) * .108f * k * (1 - .1f * low)};
        },
        [=](float, float v, vec3) { return slot(C_HAT, v < .08f ? .8f : 1); });
  return o;
}
static const vec3 PHONE{.071f, .0040f, .034f};  // half of one, metres
// Left hand, wrist at the origin: x along the fingers, y off the back of the hand, z on the thumb side. Mirrored for the right.
// grip 0 at rest, 1 a fist round a handle, 2 round a cup.
static const Mesh &handMesh(int grip, int q) {
  static Mesh M[3][3];
  Mesh &o = M[grip][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  auto R = [](vec3 c, vec3 d, float w, float t, float s = 1) {
    vec3 n = norm(vec3{-d.y, d.x, 0});
    return Ring{c, {0, 0, w}, n * t, slot(C_SKIN, s)};
  };
  if (!q) {
    float a = grip ? 1.5f : .4f;
    Ring g[] = {R({-.015f, 0, 0}, {1, 0, 0}, .024f, .017f), R({.05f, 0, 0}, {1, 0, 0}, .040f, .016f), R({.09f, -.004f, 0}, {1, -a * .5f, 0}, .039f, .013f),
                R(vec3{.09f, -.004f, 0} + vec3{cosf(a), -sinf(a), 0} * .06f, {cosf(a), -sinf(a), 0}, .030f, .010f)};
    b.loft(g, 4, 7);
    return o;
  }
  Ring p[] = {R({-.034f, 0, 0}, {1, 0, 0}, .0230f, .0212f), R({.004f, 0, 0}, {1, 0, 0}, .0265f, .0175f), R({.038f, 0, .001f}, {1, 0, 0}, .037f, .0165f),
              R({.068f, .001f, 0}, {1, 0, 0}, .041f, .015f), R({.088f, 0, 0}, {1, 0, 0}, .0395f, .0115f, .94f)};
  b.loft(p, 5, 12, true, .8f);
  for (int i = 0; i < 4; i++) {
    static const float Ln[] = {.075f, .083f, .078f, .061f};
    float z = .0300f - .0200f * i, r = i == 3 ? .0084f : .0096f, A = 0;
    vec3 c{.079f, 0, z};
    Ring g[6];
    for (int k = 0; k < 6; k++) {
      static const float thick[] = {1.02f, .95f, 1.04f, .90f, .90f, .52f};  // the joints stand out
      float s0 = grip == 1 ? (k == 1 ? 1.0f : k == 3 ? 1.25f : k == 4 ? .5f : 0) : grip ? (k == 1 ? .62f : k == 3 ? .85f : k == 4 ? .55f : 0) : (k == 1 ? .20f + .11f * i : k == 3 ? .42f + .07f * i : k == 4 ? .30f : 0);  // at rest the little finger is bent the most
      A += s0;
      vec3 d{cosf(A), -sinf(A), (1.5f - i) * (grip == 1 ? -.02f : grip ? .02f : .055f)};
      g[k] = R(c, d, r * thick[k], r * thick[k] * (k == 4 ? .92f : 1.02f), k == 2 ? .92f : 1);
      c += d * (Ln[i] * (k == 0 ? .10f : k == 4 ? .14f : .25f));
    }
    const size_t at = o.v.size();
    b.loft(g, 6, q == 2 ? 8 : 6);
    for (size_t v = at; v < o.v.size(); v++) {  // no light gets between the fingers; a nail is paler
      const vec3 n = o.v[v].n, x = o.v[v].p;
      const float in = (i ? sat(n.z) : 0) + (i < 3 ? sat(-n.z) : 0), nail = !grip && len(x - c) < .024f && n.y > .75f ? .14f : 0;
      o.v[v].c[1] = (uint8_t)std::min(250.f, o.v[v].c[1] * (1 - .52f * in * in + nail));
    }
  }
  {
    vec3 c{.012f, -.004f, .020f}, d = grip ? norm(vec3{.62f, -.62f, .48f}) : norm(vec3{.80f, -.36f, .46f});
    Ring g[5];
    for (int k = 0; k < 5; k++) {
      if (k == 2) d = grip ? norm(vec3{.72f, -.66f, -.25f}) : norm(vec3{.95f, -.30f, .04f});
      float r = k == 4 ? .005f : k == 0 ? .0135f : .0112f;
      vec3 n = norm(cross(d, vec3{0, 1, 0}));
      g[k] = {c, n * r, cross(n, d) * r * .95f, slot(C_SKIN)};
      c += d * (k == 3 ? .010f : .022f);
    }
    b.loft(g, 5, 7);
  }
  return o;
}
// Shoes: ankle at the origin, toe along +x, sole at y = -ANKLE. 0 sneaker, 1 leather, 2 boot. uv: x round the shoe, y along it, for shoe() in FS_SCENE.
static const Mesh &shoeMesh(int type, int q) {
  static Mesh M[3][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  const bool dr = type == 1;
  const int nu = q == 2 ? 28 : q ? 20 : 8, nv = q == 2 ? 24 : q ? 15 : 6;
  static const float TP[][2] = {{-.078f, -.030f}, {-.073f, .010f}, {-.055f, .028f}, {-.02f, .022f},  {.012f, .025f}, {.040f, .011f},
                                {.075f, -.012f},  {.11f, -.023f},  {.150f, -.028f}, {.182f, -.038f}, {.198f, -.060f}},
                     WD[][2] = {{-.078f, .018f}, {-.070f, .031f}, {-.045f, .037f}, {-.01f, .036f}, {.03f, .038f},
                                {.08f, .046f},   {.12f, .049f},   {.16f, .044f},  {.185f, .030f}, {.198f, .010f}};
  // from heel to toe the lasts above are longer than a foot; the ball widens towards the little toe
  auto fit = [=](vec3 p) {
    p.x *= p.x > 0 ? dr ? .93f : .87f : .95f;
    p.z *= dr ? .86f : 1;
    if (dr && p.x > .10f) p.z *= 1 - .22f * smooth(.10f, .18f, p.x);
    return p;
  };
  sheet(o, nu, nv, [=](float u, float v) {
    float x = lerp(-.078f, .198f, v), a = u * TAU, tp = curve(TP, 11, x), w = curve(WD, 10, x), c = cosf(a), s = sinf(a);
    if (dr) tp -= .010f * smooth(.02f, .1f, x);
    if (type == 2) tp += .040f * smooth(.045f, .0f, x) + .005f;
    if (!type) tp += .010f * expf(-(x - .028f) * (x - .028f) * 2600);  // the tongue
    float y = lerp(-.070f, tp, .5f + .5f * sgn(s) * powf(fabsf(s), s > 0 ? .75f : .5f));
    const float in = smooth(-.04f, .012f, y) * smooth(.07f, .0f, x);  // drawn in round the ankle
    if (x < 0) x *= 1 - (type ? .42f : .10f) * smooth(-.05f, .015f, y);
    return fit({x, y, sgn(c) * powf(fabsf(c), .72f) * w * (1 - (type == 2 ? .06f : .22f) * in)});
  }, [=](float, float, vec3) { return slot(C_SHOE); });
  const float g = dr ? .001f : type ? .006f : .004f, h0 = -ANKLE, h1 = dr ? -.070f : type ? -.056f : -.055f;
  sheet(
      o, nu, dr ? 3 : 4,
      [=](float u, float v) {
        float a = u * TAU, c = cosf(a), s = sinf(a), x = .060f + sgn(c) * powf(fabsf(c), .92f) * (.140f + g),
              w = (curve(WD, 10, clampf(x, -.066f, .180f)) + g) * powf(fabsf(s), .62f);
        float k = v < .2f ? v * 5 : v > .8f ? 1 - (v - .8f) * 5 * .5f : 1;
        k = lerp(v < .5f ? 0.f : .8f, 1.f, k);
        const float lift = .010f * smooth(.13f, .20f, x) * (v < .5f);  // the toe stands clear of the ground
        return fit({lerp(.06f, x, k), (v < .2f ? h0 : v > .8f ? h1 : lerp(h0, h1, (v - .2f) / .6f)) + lift, sgn(s) * w * k});
      },
      [=](float, float v, vec3) { return slot(C_SOLE, v < .2f ? .5f : 1); });
  if (type == 0 && q) {
    MB b(&o);
    b.st = S(slot(C_SHOE, .82f));
    b.ball({.004f, .012f, 0}, {.030f, .020f, .031f}, 10, 6);  // padding of the collar
  }
  return o;
}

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
    static vec2 dir(int k) {
      static vec2 T[B];
      if (T[0].x == 0)
        for (int i = 0; i < B; i++) {
          const float q = i * 4.f / B;
          const int s = (int)q;
          const float t = q - s, c = s == 0 ? 1 - t : s == 1 ? -t : s == 2 ? t - 1 : t, d = s == 0 ? t : s == 1 ? 1 - t : s == 2 ? -t : t - 1;
          T[i] = vec2{c, d} * (1 / hypotf(c, d));
        }
      return T[k];
    }
    vec3 mid(float q) const { return o + (q > 0 ? up * q : low * -q); }
    vec3 polar(vec3 p, vec3 &d) const {  // h, r, a; d: the way out
      const float q = dot(p - o, up);
      const vec3 e = p - mid(q);
      const float u = dot(e, x), v = dot(e, y), l = hypotf(u, v) + 1e-6f, t = v / (fabsf(u) + fabsf(v) + 1e-6f);
      d = (x * u + y * v) * (1 / l);
      return {q, l, (u < 0 ? 2 - t : t < 0 ? 4 + t : t) * (B / 4.f)};
    }
    void take(const vec3 *P, int rows, int seg, bool down) {  // the rings of a tube, down: the first is the highest
      n = std::min(rows, (int)R);
      for (int j = 0; j < n; j++) {
        const vec3 *q = P + (down ? rows - 1 - j : j) * (seg + 1);
        for (int k = 0; k < B; k++) r[j][k] = 0;
        vec3 d, a = polar(q[0], d);
        for (int i = 1; i <= seg; i++) {
          const vec3 b = polar(q[i], d);
          float w = b.z - a.z;
          w -= B * roundf(w / B);
          const float from = w > 0 ? a.z : a.z + w, to = from + fabsf(w);
          const vec2 da = vec2{dot(q[i - 1] - mid(a.x), x), dot(q[i - 1] - mid(a.x), y)}, e = vec2{dot(q[i] - mid(b.x), x), dot(q[i] - mid(b.x), y)} - da;
          for (int k = (int)ceilf(from - 1e-3f); k <= to + 1e-3f; k++) {
            const vec2 u = dir(k & (B - 1));
            const float det = u.x * e.y - u.y * e.x;
            if (fabsf(det) < 1e-9f) continue;
            const float t = (da.x * e.y - da.y * e.x) / det, s = clampf((da.x * u.y - da.y * u.x) / det, 0, 1);
            if (t > r[j][k & (B - 1)]) r[j][k & (B - 1)] = t, h[j][k & (B - 1)] = lerp(a.x, b.x, s);
          }
          a = b;
        }
        for (int k = 0; k < B; k++)
          if (r[j][k] <= 0) r[j][k] = 1, h[j][k] = -9;  // it does not go round here: out of play
      }
    }
    // The cloth's distance at height q in direction k; j the row below, -1 under the hem.
    float at(float q, int k, int &j) const {
      if (q < h[0][k]) return j = -1, r[0][k];
      for (j = 0; j + 1 < n; j++)
        if (q < h[j + 1][k]) return lerp(r[j][k], r[j + 1][k], (q - h[j][k]) / std::max(1e-4f, h[j + 1][k] - h[j][k]));
      return j = n, 9;
    }
  } hang;
  uint32_t first = 0;  // of the corners that belong to this person
  bool upright = false;
  bool cover = false;  // the next tube is cloth over the parts drawn so far
  struct Part { uint32_t at; int n, w; } part[8];
  int parts = 0;
  static constexpr float GAP = .005f;
  // Moves the first rows of P out until they hold what is under them.
  void spread(int rows, bool down) {
    const int m = std::min(rows, (int)Hang::R), w = sg + 1;
    const Vtx *V = mb->out->v.data();
    static std::vector<vec3> under;  // h, r, a of points on the parts, where this cloth hangs
    under.clear();
    float lo = 1e9f, hi = -1e9f;
    for (int k = 0; k < m * w; k++) {
      const float q = dot(P[(down ? (rows - m) * w : 0) + k] - hang.o, hang.up);
      lo = std::min(lo, q - .03f), hi = std::max(hi, q);
    }
    for (int t = 0; t < parts; t++)
      for (int j = 0; j + 1 < part[t].n; j++) {
        const Vtx *a = V + part[t].at + j * part[t].w, *b = a + part[t].w;
        vec3 d;
        for (int i = 0; i < part[t].w; i++) {
          const float ha = dot(a[i].p - hang.o, hang.up), hb = dot(b[i].p - hang.o, hang.up);
          if (std::max(ha, hb) < lo || std::min(ha, hb) > hi) continue;
          const int c = 1 + (int)(fabsf(ha - hb) * 28);
          for (int s = 0; s < c; s++) under.push_back(hang.polar(lerp(a[i].p, b[i].p, (float)s / c), d));
        }
      }
    for (int turn = 0; turn < 2; turn++) {
      hang.take(P, m, sg, down);
      float o[Hang::R][Hang::B] = {};
      bool any = false;
      for (const vec3 &q : under)
        for (int e = 0; e < 2; e++) {
          const int k = ((int)q.z + e) & (Hang::B - 1);
          int j;
          if (q.x < hang.h[0][k] - .03f) continue;
          const float by = q.y + GAP - hang.at(q.x, k, j);
          if (by <= 0 || j >= hang.n) continue;
          any = true;
          for (int i : {std::max(j, 0), std::min(j + 1, hang.n - 1)}) o[i][k] = std::max(o[i][k], j < 0 ? i ? 0 : by * (1 - (hang.h[0][k] - q.x) / .03f) : by);
        }
      if (!any) return;
      for (int j = 0; j < m; j++) {
        float e[Hang::B];
        for (int k = 0; k < Hang::B; k++) e[k] = std::min(turn ? .03f : .09f, std::max(std::max(o[j][k], .6f * std::max(o[j][(k + 1) % Hang::B], o[j][(k + Hang::B - 1) % Hang::B])), j ? .5f * o[j - 1][k] : 0));
        vec3 *q = P + (down ? m - 1 - j : j) * w;
        for (int i = 0; i <= sg; i++) {
          vec3 d;
          const float a = hang.polar(q[i], d).z;
          const int k = (int)a & (Hang::B - 1);
          q[i] += d * std::max(e[k], e[(k + 1) % Hang::B]);
        }
      }
    }
  }
  // What still comes out is pulled in, it cannot be seen there. from, to: corners of the mesh.
  void tuck(int rows, bool down, uint32_t from, uint32_t to, int least = 0) {  // least: the first row above the hem that hides anything
    hang.take(P, std::min(rows, (int)Hang::R), sg, down);
    Vtx *V = mb->out->v.data();
    for (uint32_t i = from; i < to; i++) {
      const float t = dot(V[i].p - hang.o, hang.up);
      if (t < -.62f || t > .30f || (V[i].m[0] == M_WEAR && V[i].m[3] >= 150)) continue;  // not the shoes
      vec3 d, q = hang.polar(V[i].p, d);
      const int k = (int)q.z & (Hang::B - 1), l = (k + 1) & (Hang::B - 1);
      int a, b;
      const float ra = hang.at(q.x, k, a), rb = hang.at(q.x, l, b), r_ = lerp(ra, rb, q.z - (int)q.z) - GAP * .8f;
      if (a >= least && b >= least && a < hang.n && b < hang.n && q.y > r_) V[i].p -= d * (q.y - std::max(.01f, r_));
    }
  }
  static const vec2 *circle(int seg, bool box) {
    static vec2 T[2][33][33];
    vec2 *t = T[box][seg];
    if (t[0].x == 0)
      for (int i = 0; i <= seg; i++) {
        float a = TAU * (i % seg) / seg, c = cosf(a), s = sinf(a), p = box ? .58f : 1;
        t[i] = {sgn(c) * powf(fabsf(c), p) + 1e-6f, sgn(s) * powf(fabsf(s), p)};
      }
    return t;
  }
  static const float *waves(int seg, int j) {  // unevenness round a tube, another one for each row
    static float T[33][8][33];
    float *t = T[seg][j & 7];
    if (t[0] == 0)
      for (int i = 0; i <= seg; i++) {
        const float a = TAU * (i % seg) / seg;
        t[i] = .6f * sinf(a * 3 + (j & 7) * 1.3f + .4f) + .4f * sinf(a * 5 - (j & 7) * .8f) + 1e-6f;
      }
    return t;
  }
  uint32_t put(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt) {
    if (mt == M_CLOTH) mt = M_WEAR;
    mb->out->v.push_back({p, nn, uv, {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), 255}, {mt, mt == M_FLESH ? (uint8_t)140 : (uint8_t)127, 0, mt == M_WEAR ? fab : (uint8_t)0}});
    return (uint32_t)mb->out->v.size() - 1;
  }
  void tube(const Sec *s, int n_, int seg, int c0 = 1, int c1 = 1) {  // caps: 0 open, 1 flat, 2 hollow and dark like a sleeve end
    n = n_;
    sg = seg;
    const vec2 *t = circle(seg, false), *t2 = circle(seg, true);
    int w = seg + 1;
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        float q = t[i].y > 0 ? s[j].sq : 0, k = s[j].rp > 0 ? 1 + s[j].rp * waves(seg, j)[i] : 1, x = lerp(t[i].x, t2[i].x, q) * k, y = lerp(t[i].y, t2[i].y, q) * k;
        P[j * w + i] = s[j].c + s[j].a * x + s[j].b * (y * (y > 0 ? s[j].f : s[j].k));
      }
    if (cover) {
      const bool down = dot(s[0].c - s[n - 1].c, hang.up) > 0;
      const int rows = down ? n : std::min(n, lap + 1);
      spread(rows, down);
      tuck(rows, down, first, (uint32_t)mb->out->v.size());
    }
    for (int k = 0; k < (cover ? 0 : lap * w); k++) {
      const Sec &c = s[k / w];
      vec3 o = P[k] - c.c, u = norm(cross(c.b, c.a));
      for (int q = 0; q < 2; q++) {
        vec3 d = P[k] - la[q];
        float t = clampf(dot(d, ld[q]), 0, ll), e;
        d -= ld[q] * t;
        e = len(d);
        if (e < lr)
          P[k] = la[q] + ld[q] * t + norm(projPlane(d + norm(o) * .05f - u * (.10f * std::max(0.f, dot(ld[q], c.b) / (len(c.b) + 1e-6f))), ld[q])) * lr;
      }
    }
    if (upright && lap && !cover) {  // he runs: pushing cloth out to a high knee would tear the hem, so only the rest is hidden
      const bool down = dot(s[0].c - s[n - 1].c, hang.up) > 0;
      tuck(down ? n : std::min(n, lap + 1), down, first, (uint32_t)mb->out->v.size(), 1);
    }
    auto &ov = mb->out->v;
    auto &oi = mb->out->i;
    const uint32_t base = (uint32_t)ov.size();
    ov.resize(base + n * w);
    if (parts < 8) part[parts++] = {base, n, w};
    Vtx *o = &ov[base];
    float along = from;
    if (till)
      for (int j = 1; j < n; j++) along -= len(s[j].c - s[j - 1].c);
    if (till) along += till;
    for (int j = 0; j < n; j++) {
      const Sec &q = s[j];
      if (j) along += len(q.c - s[j - 1].c);
      const float round = 3.1f * (len(q.a) + len(q.b) * (q.f + q.k) * .5f) / seg;
      const bool skin = q.mat == M_FLESH;
      const uint8_t c[4] = {MB::b8(q.col.x), MB::b8(q.col.y), MB::b8(q.col.z), 255}, m[4] = {q.mat == M_CLOTH ? M_WEAR : q.mat, skin ? (uint8_t)140 : MB::b8(q.fo), q.mat == M_CLOTH ? gar : (uint8_t)0, q.mat == M_CLOTH ? fab : (uint8_t)0};
      const vec3 *A = &P[std::max(j - 1, 0) * w], *B = &P[std::min(j + 1, n - 1) * w], *C = &P[j * w];
      vec3 *D = &N[j * w];
      for (int i = 0; i < seg; i++) {
        const vec3 rad = C[i] - q.c;
        vec3 nn = cross(C[i + 1] - C[i ? i - 1 : seg - 1], B[i] - A[i]);
        if (dot(nn, nn) < 1e-16f) nn = rad;
        if (dot(nn, rad) < 0) nn = -nn;
        D[i] = norm(nn);
      }
      D[seg] = D[0];
      for (int i = 0; i <= seg; i++, o++) {
        o->p = C[i], o->n = D[i], o->uv = {round * i, along};
        memcpy(o->c, c, 4), memcpy(o->m, m, 4);
        o->c[3] = (uint8_t)((i * 255 + seg / 2) / seg);  // how far round: 0 right, 64 front, 128 left
      }
    }
    size_t at_ = oi.size();
    oi.resize(at_ + (n - 1) * seg * 6);
    uint32_t *to = oi.data() + at_;
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        const uint32_t k = base + j * w + i;
        *to++ = k, *to++ = k + w, *to++ = k + w + 1, *to++ = k, *to++ = k + w + 1, *to++ = k + 1;
      }
    for (int e = 0; e < 2; e++)
      if (int c = e ? c1 : c0) {
        int j = e ? n - 1 : 0;
        vec3 nn = norm(s[j].c - s[e ? n - 2 : 1].c), col = c == 2 ? s[j].col * .46f : s[j].col;
        uint32_t k = put(s[j].c - nn * (c == 2 ? .03f : -.004f), nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i <= seg; i++) put(P[j * w + i], nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i < seg; i++) mb->tri(k, k + 1 + i, k + 2 + i);
      }
  }
  vec3 at(int j, float u, vec3 &nn) const {
    float x = (u - floorf(u)) * sg;
    int i = std::min(sg - 1, (int)x), k = j * (sg + 1) + i;
    x -= i;
    nn = norm(lerp(N[k], N[k + 1], x));
    return lerp(P[k], P[k + 1], x);
  }
  void ribbon(int j0, int j1, float u0, float u1, float w0, float w1, vec3 col, float lift = .004f,
              Mat mt = M_CLOTH) {  // strip along the tube; u 0 right, .25 front, .5 left, .75 back
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++) {
      float t = (float)(j - j0) / std::max(1, j1 - j0), u = lerp(u0, u1, t);
      vec3 nn, x, p = at(j, u, nn), q = at(std::min(j + 1, n - 1), u, x) - at(std::max(j - 1, 0), u, x), sd = norm(cross(nn, q)) * lerp(w0, w1, t);
      uint32_t k = put(p + sd + nn * lift, nn, {.1f, t}, col, mt);
      put(p - sd + nn * lift, nn, {.2f, t}, col, mt);
      if (j == j0) b = k;
    }
    for (int j = 0; j < j1 - j0; j++) {
      uint32_t k = b + j * 2;
      mb->tri(k, k + 1, k + 3);
      mb->tri(k, k + 3, k + 2);
    }
  }
  // A band with edges that lies on the tube along points of (row, u), rows in fractions.
  void band(const vec2 *q, int m, float w, vec3 col, float up) {
    std::vector<vec3> c(m), nn(m);
    for (int i = 0; i < m; i++) {
      const float r = clampf(q[i].x, 0, n - 1.f);
      const int j = std::min((int)r, n - 2);
      vec3 a, b, p = at(j, q[i].y, a), o = at(j + 1, q[i].y, b);
      c[i] = lerp(p, o, r - j), nn[i] = norm(lerp(a, b, r - j));
    }
    const uint32_t b = (uint32_t)mb->out->v.size();
    for (int i = 0; i < m; i++) {
      const vec3 sd = norm(cross(nn[i], c[std::min(i + 1, m - 1)] - c[std::max(i - 1, 0)]));
      put(c[i] + sd * w - nn[i] * .006f, sd, {0, .1f * i}, col * .8f, M_CLOTH);
      put(c[i] + sd * (w * .9f) + nn[i] * up, norm(nn[i] + sd * .5f), {.01f, .1f * i}, col, M_CLOTH);
      put(c[i] - sd * (w * .9f) + nn[i] * up, norm(nn[i] - sd * .5f), {.04f, .1f * i}, col, M_CLOTH);
      put(c[i] - sd * w - nn[i] * .006f, -sd, {.05f, .1f * i}, col * .8f, M_CLOTH);
    }
    for (int i = 0; i + 1 < m; i++)
      for (uint32_t e = 0; e < 3; e++) {
        const uint32_t k = b + i * 4 + e;
        mb->tri(k, k + 1, k + 5), mb->tri(k, k + 5, k + 4);
      }
  }
  void apron(int top, const Sec *low, int nl, vec3 col) {  // bib laid on rows top..0 of the shirt, then down over the lap along the sections low
    const int K = 8, m = top + 1 + nl;
    vec3 q[12][K + 1];
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++) {
        float x = 2.f * i / K - 1;
        if (j <= top) {
          vec3 nn;
          q[j][i] = at(top - j, .25f - x * lerp(.075f, .20f, smooth(0, .55f, (float)j / top)), nn);
          q[j][i] += nn * (.012f + (j == top) * .016f);
        } else {
          const Sec &c = low[j - top - 1];
          float a = x * 1.2f;
          q[j][i] = c.c + c.a * sinf(a) + c.b * (c.f * cosf(a));
        }
      }
    uint32_t b = (uint32_t)mb->out->v.size();
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++)
        put(q[j][i], norm(cross(q[j][std::min(i + 1, K)] - q[j][std::max(i - 1, 0)], q[std::max(j - 1, 0)][i] - q[std::min(j + 1, m - 1)][i])),
            {.5f * i / K, .12f * j}, col, M_CLOTH);
    for (int j = 0; j + 1 < m; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + K + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + 1);
      }
  }
  void print(int j0, int j1, float u0, float u1, vec4 uv) {  // picture from the sign atlas wrapped onto the cloth
    const int K = 8;
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++)
      for (int i = 0; i <= K; i++) {
        vec3 nn, p = at(j, lerp(u0, u1, (float)i / K), nn);
        uint32_t k = put(p + nn * .004f, nn, {lerp(uv.x, uv.z, (float)i / K), lerp(uv.y, uv.w, (float)(j - j0) / (j1 - j0))}, {.92f, .92f, .92f}, M_SIGN);
        if (j == j0 && !i) b = k;
      }
    for (int j = 0; j < j1 - j0; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + K + 1);
      }
  }
};
static vec3 limbAt(vec3 a, vec3 k, vec3 c, float t, vec3 &d) {  // t 0..1 along the first bone, 1..2 along the second, rounded at the joint
  const float w = .30f;
  if (t < 1 - w) {
    d = norm(k - a);
    return lerp(a, k, t);
  }
  if (t > 1 + w) {
    d = norm(c - k);
    return lerp(k, c, t - 1);
  }
  vec3 k0 = lerp(a, k, 1 - w), k1 = lerp(k, c, w);
  float q = (t - 1 + w) / (2 * w);
  d = norm(lerp(k - k0, k1 - k, q));
  return lerp(lerp(k0, k, q), lerp(k, k1, q), q);
}
struct LSec {
  float t, r, f, k;
  vec3 col;
  Mat mat;
  float fo = .5f;
};  // limb section: position along the limb, radius, front and back bulge, folds
static void limb(Skin &sk, vec3 a, vec3 k, vec3 c, vec3 s0, vec3 s1, const LSec *q, int n, int seg, int c0, int c1, const Sec *pre = nullptr, int np = 0, float rp = 0) {  // pre: sections before the first of the limb
  Sec g[36];
  for (int i = 0; i < np; i++) g[i] = pre[i];
  vec3 prev = s0;
  for (int i = 0; i < n; i++) {
    vec3 d, p = limbAt(a, k, c, q[i].t, d);
    vec3 s = norm(projPlane(q[i].t > 1.2f ? lerp(prev, s1, .35f) : prev, d));
    prev = s;
    g[np + i] = {p, s * q[i].r, cross(s, d) * q[i].r, q[i].f, q[i].k, q[i].col, q[i].mat, 0, q[i].fo, rp};
  }
  sk.tube(g, np + n, seg, c0, c1);
}
static Finish faceFinish(const Look &L) {  // everything FS_SCENE paints on a face, in the three spare bytes of its corners
  const vec3 c = L.hair * std::min(1.f, .60f / (std::max(L.hair.x, std::max(L.hair.y, L.hair.z)) + 1e-4f));
  const float v = std::max(c.x, std::max(c.y, c.z)) + 1e-4f, g = c.y / v, b = c.z / v;
  const int tint = b > .80f ? 0 : g < .60f ? 2 : g > .72f ? 3 : 1;  // grey or black, brown, ginger, blond
  const int scalp = L.hairT == 22 ? 3 : L.hatT == 9 ? 2 : L.hairT == 3 || L.hairT == 10 ? 1 : L.hairT == 8 ? 2 : 0;
  Finish f = S(L.skin, M_FLESH);
  f.param = (1 | shortBeard(L.beard) << 1 | L.fem << 4 | (int)(sat(L.age) * 3 + .5f) << 5 | (L.town > 0) << 7) / 255.f;
  f.emis = ((int)(sat(v) * 15 + .5f) | tint << 4 | scalp << 6) / 255.f;
  f.rough = (L.eyes | L.freckles << 2 | L.makeup << 4 | (L.seed & 3) << 6) / 255.f;
  return f;
}
static mat4 frame(vec3 x, vec3 y, vec3 z, vec3 p, float s = 1) {
  mat4 r;
  r.m[0] = x.x * s;
  r.m[1] = x.y * s;
  r.m[2] = x.z * s;
  r.m[4] = y.x * s;
  r.m[5] = y.y * s;
  r.m[6] = y.z * s;
  r.m[8] = z.x * s;
  r.m[9] = z.y * s;
  r.m[10] = z.z * s;
  r.m[12] = p.x;
  r.m[13] = p.y;
  r.m[14] = p.z;
  return r;
}

// Body silhouette by height above the pelvis: half width, front depth, back depth.
static vec3 torso(float v, bool fem) {
  static const float M_[][4] = {{-.17f, .080f, .050f, .055f}, {-.10f, .155f, .098f, .122f}, {0, .166f, .106f, .128f},    {.09f, .154f, .104f, .100f},
                                {.18f, .152f, .108f, .094f},  {.28f, .163f, .121f, .106f},  {.36f, .174f, .122f, .114f}, {.41f, .174f, .108f, .112f},
                                {.45f, .146f, .084f, .096f},  {.483f, .098f, .066f, .078f}, {.512f, .064f, .060f, .060f}},
                     F_[][4] = {{-.17f, .080f, .050f, .058f}, {-.10f, .165f, .094f, .128f}, {0, .164f, .094f, .126f},    {.09f, .134f, .086f, .092f},
                                {.18f, .121f, .088f, .082f},  {.28f, .142f, .128f, .092f},  {.36f, .150f, .118f, .100f}, {.41f, .150f, .098f, .098f},
                                {.45f, .134f, .078f, .084f},  {.483f, .090f, .060f, .068f}, {.512f, .055f, .050f, .052f}};
  const float(*t)[4] = fem ? F_ : M_;
  if (v <= t[0][0]) return {t[0][1], t[0][2], t[0][3]};
  for (int i = 1; i < 11; i++)
    if (v <= t[i][0]) {
      float k = (v - t[i - 1][0]) / (t[i][0] - t[i - 1][0]);
      return {lerp(t[i - 1][1], t[i][1], k), lerp(t[i - 1][2], t[i][2], k), lerp(t[i - 1][3], t[i][3], k)};
    }
  return {t[10][1], t[10][2], t[10][3]};
}
static vec3 legColour(const Look &L) { return !L.skirt ? L.pants : L.topT == 4 || L.stripes || (L.wear & WR_TIE) ? L.skin : L.trim; }
static int lodFor(float dist) { return dist < 12 ? 0 : dist < 34 ? 1 : 2; }  // which level of detail suits a person this far from the camera
#include "figures.h"
static void drawPerson(MB &m, const Skel &s, const Look &L, int lod) {       // lod 0 near, 1 middle, 2 far
  if (bodyKit.on) return figures.draw(m, s, L, lod);
  const vec3 *j = s.j;
  static Skin sk;
  sk.mb = &m;
  const int Q = L.hero ? 2 : lod ? 0 : 1, sg = Q == 2 ? 20 : Q ? 14 : 8, tt = L.topT;
  const float bk = L.bulk;
  vec3 hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), up = norm(j[J_CHEST] - j[J_PELVIS]), nu = norm(j[J_NECK] - j[J_CHEST]),
       hf = norm(cross(up, hr)), sf = norm(cross(nu, sr)), pv = j[J_PELVIS], ch = j[J_CHEST], hd = j[J_HEAD];
  auto ring = [&](float v, float lo, float ex, vec3 col, Mat mt = M_CLOTH) {  // body cross-section at height v, loosened by a factor plus a margin
    float t = smooth(0, .34f, v);
    vec3 r = norm(lerp(hr, sr, t)), f = norm(lerp(hf, sf, t)), w = torso(v, L.fem);
    w.y += L.belly * .085f * expf(-(v - .13f) * (v - .13f) * 60);
    vec3 c = v < .36f ? pv + up * v : ch + nu * (v - .36f);
    float b = v > .44f ? lerp(1.f, bk, .4f) : bk;
    return Sec{c, r * (w.x * lo * b + ex), f, w.y * lo * b + ex, w.z * lo * b + ex, col, mt};
  };
  float lift = .50f * sat(1 + dot(up, norm(j[J_KNL] + j[J_KNR] - j[J_HIPL] - j[J_HIPR])) - .15f);  // the front of a top rides up as the hips fold
  const float sits = sat((lift - .12f) * 5);  // in a seat: cloth gathers in the lap, a skirt falls over the knees
  const auto fore = [&](int h) { return dot(norm(j[h + 1] - j[h]), up); };
  const bool upright = lift < .12f, stands = upright && std::max(fore(J_HIPL), fore(J_HIPR)) < -.68f;  // or walks: cloth is spread over his thighs. Sitting or running it is only kept off them
  auto over = [&](Sec c, float v) {  // a hem below the hips hangs over the thighs instead of cutting into them
    if (tt == 3 || (stands && tt == 0 && L.skirt)) return c;
    for (int q = 0; q < 2 && v < .03f; q++) {
      vec3 hp = j[q ? J_HIPR : J_HIPL], d = norm(j[q ? J_KNR : J_KNL] - hp),
           o = hp + d * std::min(.22f, std::max(0.f, -v + .01f) / std::max(.35f, -dot(d, up))) - c.c;
      float r = lerp(.090f, .103f, sat((L.baggy - 1) / .55f)) * lerp(1.f, bk, .7f) + .016f, fe = dot(o, hf) + r, w = len(c.a),
            we = std::min(fabsf(dot(o, hr)) + r, w + (stands ? .02f : .05f));
      c.f = std::max(c.f, std::min(fe, c.f + .10f));
      if (we > w) c.a = c.a * (we / w);
    }
    c.sq = smooth(.06f, -.08f, v) * (stands ? .5f : .9f);
    float up_ = lift * smooth(.10f, -.10f, v);
    c.b = c.b + up * up_;
    c.k *= 1 - .22f * up_;
    return c;
  };
  // a point on the pair of thighs and shins, for coats and skirts that hang around both
  auto drape = [&](float t, float r, vec3 col) {
    vec3 dl, dr, a = limbAt(j[J_HIPL], j[J_KNL], j[J_ANL], t, dl), b = limbAt(j[J_HIPR], j[J_KNR], j[J_ANR], t, dr), d = norm(dl + dr),
                 x = norm(projPlane(hr, d)), y = cross(x, d), q = b - a;
    float h = fabsf(dot(q, x)) * .5f + r, g = fabsf(dot(q, y)) * .5f + r * .92f;
    return Sec{(a + b) * .5f, x * h, y, g, g, col, M_CLOTH};
  };
  Sec g[34];
  LSec l[34];
  int n = 0;
  vec3 T = L.top * std::min(1.f, .62f / std::max(L.top.x, std::max(L.top.y, L.top.z))), dk = T * .82f;  // white cloth is kept below burning out in the sun
  const bool tied = L.wear & WR_TIE, shirt = tt == 0 && (L.shirt || tied);
  const bool tuck = shirt && !L.skirt && !(L.wear & WR_SHORTS) && (tied || L.seed % 3 == 0);  // in his trousers, under a belt
  if (lod > 1 && shirt) T = T * (L.pat == 1 ? .52f : L.pat == 5 ? .70f : 1);
  sk.gar = 0, sk.from = sk.till = 0;
  sk.lr = lerp(.088f, .100f, sat((L.baggy - 1) / .55f)) * lerp(1.f, bk, .7f) + .012f;
  for (int q = 0; q < 2; q++) {
    sk.la[q] = j[q ? J_HIPR : J_HIPL];
    sk.ld[q] = norm(j[q ? J_KNR : J_KNL] - sk.la[q]);
  }

  sk.parts = 0, sk.upright = upright, sk.cover = false, sk.first = (uint32_t)m.out->v.size();
  {
    const vec3 d = (j[J_KNL] + j[J_KNR]) * .5f - pv;
    sk.hang.o = pv, sk.hang.up = up, sk.hang.x = hr, sk.hang.y = hf, sk.hang.low = d * (1 / std::max(.15f, -dot(d, up)));
  }

  if (lod > 1) {  // a small figure: six tubes, a head and whatever has a strong outline
    const bool bare_ = L.skirt || (L.wear & WR_SHORTS);
    vec3 body = L.wear & WR_VEST ? vec3{.80f, .30f, .04f} : T;
    const float lo = tt == 0 ? 1.06f : tt == 5 ? 1.24f : 1.13f, hem = tt == 3 ? -.10f : tt == 4 ? -.16f : L.skirt ? -.02f : -.09f;
    g[n++] = ring(-.16f, .8f, 0, L.pants);
    g[n++] = ring(-.07f, 1.05f, .004f, L.pants);
    g[n++] = ring(.05f, 1, 0, L.pants);
    if (L.skirt) {
      g[0] = ring(.05f, 1.02f, .004f, L.pants);
      g[1] = drape(.45f, .10f, L.pants);
      g[2] = drape(1.05f, .11f, L.pants * .9f);
    }
    if (tt != 3) sk.tube(g, n, 6, 1, 0);
    n = 0;
    if (tt == 3) {
      g[n++] = drape(.95f, .115f, T * .85f);
      g[n++] = drape(.45f, .115f, T);
    }
    g[n++] = ring(hem, lo, .010f, body * .92f);
    g[n++] = ring(.14f, lo, .010f, body);
    g[n++] = ring(.33f, lo, .010f, body);
    g[n++] = ring(.44f, lo, .006f, T);
    g[n++] = ring(.515f, 1, .002f, T * .9f);
    sk.tube(g, n, 6, 0, 1);
    for (int q = 0; q < 2; q++) {
      vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], f = norm(j[q ? J_TOER : J_TOEL] - an),
           u = norm(projPlane(kn - an, f)), sd = cross(f, u);
      float w = sat((L.baggy - 1) / .55f), r = lerp(1.f, bk, .7f);
      vec3 c = legColour(L), c2 = L.wear & WR_SHORTS && !L.skirt ? L.skin : c;
      const LSec e[] = {{0, .080f * r, 1, 1.2f, c, M_CLOTH},
                        {.5f, lerp(.077f, .098f, w) * r, 1, 1, c, M_CLOTH},
                        {1, lerp(.061f, .087f, w) * r * (bare_ ? .85f : 1), 1, 1, c2, M_CLOTH},
                        {1.95f, (bare_ ? .040f : lerp(.057f, .100f, w)) * r, 1.1f, 1, c2, M_CLOTH}};
      limb(sk, hp, kn, an - u * .02f, hr, sd, e, 4, 5, 0, 0);
      vec3 so = an - u * .045f;
      Sec b[] = {{so - f * .07f, sd * .042f, u * .038f, 1, 1, L.shoe, M_CLOTH}, {so + f * .17f - u * .012f, sd * .044f, u * .022f, 1, 1, L.shoe, M_CLOTH}};
      sk.tube(b, 2, 4);
    }
    for (int q = 0; q < 2; q++) {
      vec3 sh = j[q ? J_SHR : J_SHL] - nu * .02f, el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f);
      float r = (tt == 0 ? 1.05f : tt == 5 ? 1.4f : 1.2f) * (L.fem ? .88f : 1.f);
      vec3 c = tt == 0 ? (L.longS ? L.top2 : L.skin) : T, hand = L.wear & WR_GLOVES ? L.glove : L.skin;
      const Mat hm = L.wear & WR_GLOVES ? M_CLOTH : M_FLESH;
      const LSec e[] = {{0, .050f * r, 1, 1, T, M_CLOTH},
                        {.6f, .054f * r, 1, 1, T, M_CLOTH},
                        {1, .044f * r, 1, 1, c, M_CLOTH},
                        {1.7f, .036f * r, 1, 1, c, M_CLOTH},
                        {1.76f, .034f, 1, 1, hand, hm}};
      limb(sk, sh + in * .03f, el, ha, nu, nu, e, 5, 4, 1, 0);
      vec3 d = norm(ha - el);
      Sec h[] = {{ha - d * .05f, nu * .030f, sf * .028f, 1, 1, hand, hm}, {ha + d * .11f, nu * .030f, sf * .022f, 1, 1, hand * .95f, hm}};
      for (Sec &x : h) {
        x.a = norm(projPlane(sf, d)) * .036f;
        x.b = norm(cross(d, x.a)) * .026f;
      }
      sk.tube(h, 2, 4, 0, 1);
    }
    vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw));
    m.X = frame(fw, hu, cross(fw, hu), hd, L.fem ? .90f : .95f);
    m.st = S(L.skin, M_FLESH, .55f);
    m.ball({.004f, -.010f, 0}, {.090f, .125f, .074f}, 7, 4);
    m.cyl({-.02f, -.17f, 0}, {-.01f, -.07f, 0}, .055f, .050f, 5, false);
    const float th = L.hairT == 2 ? 1.35f : L.hairT == 3 ? .97f : 1.05f;
    if (L.hatT) {
      m.st = S(L.hat, M_CLOTH, .9f);
      m.ball({-.012f, .062f, 0}, {.110f, L.hatT == 8 ? .16f : .105f, .096f}, 6, 4);
      if (L.hatT == 9) m.ball({-.020f, -.100f, 0}, {.078f, .085f, .082f}, 6, 4);
      if (L.hatT > 1 && L.hatT != 5 && L.hatT < 8)
        m.box({L.capBack                    ? -.10f
               : L.hatT == 4 || L.hatT == 3 ? 0
                                            : .10f,
               .040f, 0},
              {L.hatT == 3 || L.hatT == 4 ? .15f : .07f, .006f, L.hatT == 3 || L.hatT == 4 ? .14f : .07f});
    }
    if (L.hairT != 22 && (!L.hatT || (L.fem && L.hatT != 9))) {
      m.st = S(L.hair, M_CLOTH, .9f);
      m.ball({-.026f, .030f, 0}, {.088f * th, .108f * th, .082f * th}, 6, 4);
      if (L.hairT == 1 || L.hairT == 5 || L.hairT == 14) m.ball({-.050f, -.09f, 0}, {.050f, .13f, .078f}, 5, 3);
    }
    m.X = mat4();
    if (L.bag == 1) {
      m.X = frame(sf, nu, sr, ch);
      m.st = S(L.bagC, M_CLOTH, .9f);
      m.box({-.175f * bk, -.07f, 0}, {.065f, .185f, .135f});
      m.X = mat4();
    } else if (L.bag > 1 && L.bag < 4) {
      m.X = mTrans(j[J_HAR]) * mQuat(qbasis(norm(flat(hf)), {0, 1, 0}));
      m.st = S(L.bagC, M_PLAIN, .6f);
      m.box({0, -.22f, 0}, {.17f, .14f, .045f});
      m.X = mat4();
    }
    return;
  }

  // ---- hips, legs and shoes
  bool bare = L.skirt;
  const bool denim = L.legT == 1 || (!L.legT && L.pants.z > L.pants.x * 1.25f && tt != 4 && tt != 6 && !(L.wear & WR_BELT));
  const int cut = denim ? 1 : tt == 4 || tt == 3 || tied || L.wear & (WR_BELT | WR_BRASS) ? 2 : L.stripes ? 3 : L.legT;
  const uint8_t legFab = denim ? 90 : L.stripes ? 120 : cut == 3 ? 30 : cut == 2 ? 75 : 60;
  sk.fab = legFab;
  vec3 pc = tt == 3 ? T : L.pants;
  const auto apart = [&](int h) { return fabsf(dot(norm(j[h + 1] - j[h]), hr)); };
  const bool seat = Q && !bare && upright && std::max(fore(J_HIPL), fore(J_HIPR)) < -.50f && std::max(apart(J_HIPL), apart(J_HIPR)) < .40f && tt != 3;  // not with legs flung to the side  // hips and thighs in one piece, see below
  {  // what a long coat hides has the coat's colour, so nothing dark shows through it in mid stride
    const float V[] = {-.182f, -.165f, -.135f, -.09f, -.03f, .04f, tuck ? .044f : .10f};
    for (float v : V)
      g[n++] = ring(v, (1.02f + lift * (bare || tt == 3 ? 0 : 1.6f) * smooth(-.105f, -.16f, v)) * (v < -.17f ? .72f : v > .01f ? (tuck ? 1.035f : .95f) : 1), tuck && v > .01f ? .005f : .002f, pc * (v < -.17f ? .7f : 1)), g[n - 1].fo = .74f, g[n - 1].f *= v < -.10f && !bare ? .86f : v < -.05f ? .95f : 1;  // the thighs lie in front of it
    if (!seat) sk.tube(g, n, sg);
  }
  vec4 row[2][24];  // of each trouser leg: t, uv along, uv all the way round, folds; the seat goes on with them
  int rows[2] = {}, code[2] = {};
  const float under = seat ? .82f : 1;  // how thick the leg is where the seat hides it
  const auto note = [&](int q) {
    const auto &t = sk.part[sk.parts - 1];
    rows[q] = std::min(n, 24), code[q] = sk.gar;
    for (int i = 0; i < rows[q]; i++) {
      const Vtx *v = &m.out->v[t.at + i * t.w];
      row[q][i] = {l[i].t, v[0].uv.y, v[t.w - 1].uv.x / (l[i].t < .2f ? under : 1), v[0].m[1] / 255.f};
    }
  };
  for (int q = 0; q < 2; q++) {
    vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], to = j[q ? J_TOER : J_TOEL], leg = norm(an - kn), f = norm(to - an),
         uf = an - j[q ? J_SOR : J_SOL];
    float ul = len(uf);
    uf = ul > .06f && ul < .105f ? uf / ul : -leg;
    uf = norm(projPlane(uf, f));
    vec3 sd = cross(f, uf);
    float b = L.baggy, w = sat((b - 1) / .55f), th = lerp(1.f, bk, .7f) * (L.fem ? 1.03f : 1.f);
    vec3 c = legColour(L);
    const bool skin = bare && c.x == L.skin.x;
    Mat mt = skin ? M_FLESH : M_CLOTH;
    float bend_ = 1 - dot(norm(kn - hp), leg);
    n = 0;
    auto sec = [&](float t, float r, float fr, float kr, float sh) {
      const float fo = .56f + .26f * expf(-t * t * 30) + (.22f + .25f * bend_) * expf(-(t - 1) * (t - 1) * 14) + (.16f + .22f * w) * smooth(1.55f, 1.85f, t);
      l[n++] = {t, r, fr, kr, (tt == 3 && t < .7f ? T : c) * sh, mt, std::min(1.f, fo)};
    };
    vec3 a0 = hp - norm(kn - hp) * .05f + hf * -.004f, end = an - uf * (bare ? -.01f : lerp(.030f, .046f, w)) + f * (bare ? 0 : .012f * w);
    auto lr = [&](float x, float y) { return lerp(x, y, w) * th; };
    const bool sh_ = L.wear & WR_SHORTS;
    if (bare || sh_) {
      if (sh_) {
        c = L.skin;
        mt = M_FLESH;
        end = an + uf * .01f;
      }
      sec(0, .075f, 1, 1, 1);
      sec(.5f, .072f, 1, 1, 1);
      sec(.85f, .057f, 1, 1, 1);
      sec(1.02f, .052f, 1.1f, .95f, 1);
      sec(1.3f, .050f, .9f, 1.25f, 1);
      sec(1.6f, .043f, .95f, 1.1f, 1);
      sec(1.88f, .034f, 1, 1, 1);
      sec(2, .034f, 1, 1, 1);
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 16 : Q ? 11 : 7, 1, 1);
    }
    if (sh_) {
      n = 0;
      c = L.pants;
      mt = M_CLOTH;
      sec(0, .066f * th * under, 1, 1.35f, .96f);
      sec(.08f, .084f * th * under, .95f, 1.38f, 1);
      sec(.3f, lr(.090f, .098f), 1, 1.17f, 1);
      sec(.65f, lr(.086f, .104f), 1.05f, 1, 1);
      sec(.95f, lr(.082f, .110f), 1.08f, 1, .98f);
      sec(1.02f, lr(.083f, .112f), 1.08f, 1, .88f);
      sk.fab = legFab, sk.gar = G_LEG | (5 + 8 * !q) << 4, sk.till = 1;
      limb(sk, a0, kn, end, hr, sd, l, n, Q ? 14 : 8, 1, 2);
      if (seat) note(q);
    } else if (!bare) {
      sec(0, .066f * th * under, 1, 1.35f, .96f);
      sec(.08f, .083f * th * under, .95f, 1.38f, 1);
      sec(.26f, lr(.088f, .096f), 1.0f, 1.17f, 1);
      sec(.55f, lr(.077f, .098f), 1.05f, 1, 1);
      if (Q) sec(.80f, lr(.067f, .092f), 1.04f, 1, 1);
      sec(1.0f, lr(.061f, .087f), 1.08f + .1f * bend_, .95f - .2f * bend_, 1.04f);
      if (Q) sec(1.2f, lr(.060f, .088f), 1, 1.04f, .98f);
      sec(1.45f, lr(.058f, .092f), .96f, 1.1f, .98f);
      if (Q) {
        float z = w * .006f + .001f;
        sec(1.60f, lr(.053f, .095f), 1, 1.03f, 1);
        sec(1.70f, lr(.051f, .095f) + z * .6f, 1.02f, 1.05f, 1.02f);
        sec(1.745f, lr(.050f, .093f) - z, 1.05f, .97f, .88f);
        sec(1.80f, lr(.050f, .097f) + z * .3f, 1.0f, 1.08f, 1.02f);
        sec(1.85f, lr(.050f, .098f) + z * .3f, 1.10f, 1.02f, 1);
        sec(1.89f, lr(.050f, .096f) - z, 1.12f, .94f, .86f);
      }
      sec(1.95f, lr(.052f, .101f), 1.14f, 1.03f, 1);
      sec(2.0f, lr(.053f, .102f), 1.17f, 1.02f, .92f);
      sk.fab = legFab, sk.gar = G_LEG | (cut + 8 * !q) << 4, sk.till = 1;
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 20 : Q ? 14 : 8, 1, 2, nullptr, 0, Q ? .030f : 0);
      if (seat) note(q);
      if (L.stripes && Q)
        for (float o : {-.022f, .022f}) sk.ribbon(2, n - 1, (q ? 0 : .5f) + o, (q ? 0 : .5f) + o, .008f, .008f, L.trim, seat ? .0090f : .004f);
    }
    sk.gar = 0, sk.till = 0;
    Finish pal[C_N];
    pal[C_SHOE] = S(L.shoe, M_WEAR, .5f, 0, (150 + 20 * L.shoeT) / 255.f);
    pal[C_SOLE] = S(L.sole * std::min(1.f, .74f / (L.sole.x + 1e-3f)), M_WEAR, .5f, 0, (L.shoeT ? 230 : 210) / 255.f);
    stamp(m, shoeMesh(L.shoeT, Q), frame(f, uf, sd, an, L.fem ? .90f : 1), pal);
  }
  if (seat) {  // the seat of the trousers: round the hips and both thighs like one cloth, down to where the legs part
    static const float V[] = {-.205f, -.178f, -.150f, -.118f, -.080f, -.035f, .010f, 0};
    const int K = Q == 2 ? 28 : 24, R = 8;
    const float b = L.baggy, w = sat((b - 1) / .55f), th = lerp(1.f, bk, .7f) * (L.fem ? 1.03f : 1.f);
    const bool sh_ = L.wear & WR_SHORTS;
    vec3 P[8][29];
    float rad_[8][29];
    struct { float x, y, r, f, k, t, len, swing; } leg[8][2];
    for (int j = 0; j < R; j++) {
      const float v = j == R - 1 ? (tuck ? .044f : .10f) : V[j];
      const Sec c = ring(v, v > .02f ? (tuck ? 1.025f : .95f) : 1.02f, .002f, pc);
      const float below = smooth(-.035f, -.178f, v), rx = len(c.a) * (1 - .80f * below), rf = c.f * (1 - .84f * below), rb = c.k * (1 - .72f * below);
      for (int q = 0; q < 2; q++) {
        const vec3 hp = s.j[q ? J_HIPR : J_HIPL], kn = s.j[q ? J_KNR : J_KNL], d = norm(kn - hp), a0 = hp - d * .05f + hf * -.004f, u = kn - a0;
        const float t = dot(c.c - a0, up) / dot(u, up);
        const vec3 at = a0 + u * t - c.c;
        const float r26 = sh_ ? lerp(.090f, .098f, w) : lerp(.088f, .096f, w), r55 = sh_ ? lerp(.087f, .103f, w) : lerp(.077f, .098f, w);
        const auto thick = [&](float t) { return t < .08f ? lerp(.066f, .083f, sat(t / .08f)) : t < .26f ? lerp(.083f, r26, (t - .08f) / .18f) : lerp(r26, r55, std::min(1.f, (t - .26f) / .29f)); };
        // A thigh that swings: a level cut meets its front and its back at other places along it.
        const float r = t < -.06f ? 0 : thick(t), swing = dot(d, hf) / len(u), tf = t + .085f * swing, tb = t - .115f * swing, tilt = 1 / (std::max(.6f, -dot(d, up)) * std::max(.01f, r)),
                    kr = thick(tb) * (tb < .26f ? lerp(1.38f, 1.17f, sat((tb - .08f) / .18f)) : lerp(1.17f, 1, sat((tb - .26f) / .29f))), fr = thick(tf) * lerp(.95f, 1, sat((tf - .08f) / .18f));
        leg[j][q] = {dot(at, hr), dot(at, hf), r * th, fr * tilt, kr * tilt, t, len(u), -swing * dot(d, up)};
      }
      for (int i = 0; i <= K; i++) {
        const float a = TAU * (i % K) / K, x = cosf(a), y = sinf(a), ry = y > 0 ? rf : rb;
        float o = 1 / sqrtf(x * x / (rx * rx) + y * y / (ry * ry));
        for (const auto &l : leg[j]) {
          if (l.r < .01f || j > 5) continue;
          float far_ = 0;
          for (float e : {l.f, l.k}) {
            const float A = x * x + y * y / (e * e), B = x * l.x + y * l.y / (e * e), C = l.x * l.x + l.y * l.y / (e * e) - l.r * l.r, D = B * B - A * C;
            if (D <= 0) continue;
            const float t = (B + sqrtf(D)) / A;
            if ((t * y > l.y) == (e == l.f)) far_ = std::max(far_, t);
          }
          if (far_ > 0) {
            const float h = sat(.5f + .5f * (far_ - o) / .022f);
            o = lerp(o, lerp(o, far_, h) + .022f * h * (1 - h) * (j > 0), j < 5 ? 1.f : .5f);  // the hip swells into the thigh over two rows
          }
        }
        rad_[j][i] = o;
      }
    }
    for (int j = 0; j < R; j++)
      for (int i = 0; i <= K; i++) {
        const float a = TAU * (i % K) / K, x = cosf(a), top = tuck ? .044f : .10f, v0 = j == R - 1 ? top : V[j], v = v0 + (j < 3 ? .015f * (3 - j) * smooth(.50f, .12f, fabsf(x)) : 0);  // it arches between the legs
        int k = j;
        while (k < 5 && V[k + 1] < v) k++;
        const float in = j == 0 ? -.0055f : j == 1 ? .0028f : j < 6 ? .0055f : 0, o = (v > v0 ? lerp(rad_[k][i], rad_[k + 1][i], (v - V[k]) / (V[k + 1] - V[k])) : rad_[j][i]) + in;  // clear of the legs, then into them within one row
        P[j][i] = pv + up * v + (hr * x + hf * sinf(a)) * o;
      }
    sk.fab = legFab;
    // Right leg behind, right leg in front, left leg. Each corner is drawn as that of its leg would be, so the cloth has no edge where the two meet.
    static const uint8_t Fr[][2] = {{3, 4}, {0, 1}, {1, 3}};
    for (int e = 0; e < 3; e++) {
      const int q = e < 2, i0 = Fr[e][0] * K / 4, w_ = (Fr[e][1] - Fr[e][0]) * K / 4 + 1;
      const uint32_t b0 = (uint32_t)m.out->v.size();
      if (sk.parts < 8) sk.part[sk.parts++] = {b0, R, w_};
      sk.gar = (uint8_t)code[q];
      for (int j = 0; j < R; j++) {
        const auto &g_ = leg[j][q];
        const vec4 *t = row[q];
        const vec3 o = ring(j == R - 1 ? (tuck ? .044f : .10f) : V[j], 1, 0, pc).c;
        for (int c = 0; c < w_; c++) {
          const int i = i0 + c;
          vec3 nn = cross(P[j][(i + 1) % K] - P[j][(i + K - 1) % K], P[std::min(j + 1, R - 1)][i % K] - P[std::max(j - 1, 0)][i % K]);
          if (dot(nn, P[j][i % K] - P[j][(i + K / 2) % K]) < 0) nn = -nn;
          const float dx = dot(P[j][i % K] - o, hr) - g_.x, dy = dot(P[j][i % K] - o, hf) - g_.y;
          const float at_ = g_.t + dy * g_.swing;  // how far down the leg this corner is
          int k = 0;
          while (k < rows[q] - 2 && t[k + 1].x < at_) k++;
          const float x = std::max(0.f, (at_ - t[k].x) / (t[k + 1].x - t[k].x)), y = lerp(t[k].y, t[k + 1].y, x) + std::min(0.f, at_) * g_.len, wide = lerp(t[k].z, t[k + 1].z, x), fold = lerp(t[k].w, t[k + 1].w, x);
          float u = atan2f(dy / (dy > 0 ? g_.f : g_.k), dx) / TAU;
          if (e == 0) u = u > 0 ? (u > .25f ? .5f : 1) : u + 1;
          // Corners on the middle line fall past the range of a swung leg: they go to the end they belong to.
          if (e == 1) u = u < -.25f ? .5f : clampf(u, 0, .5f);
          if (e == 2) u = c < w_ / 2 ? (u < -.25f ? u + 1 : std::max(u, 0.f)) : u < 0 ? u + 1 : u < .25f ? 1 : u;
          const uint32_t at = sk.put(P[j][i % K], norm(nn), {u * wide, y}, pc, M_CLOTH);
          Vtx &v = m.out->v[at];
          v.c[3] = MB::b8(u), v.m[1] = MB::b8(lerp(fold, .5f, std::max(std::min(1.f, j / 3.f), smooth(.60f, .30f, fabsf(cosf(TAU * i / K)))))), v.m[2] = sk.gar;
        }
      }
      for (int j = 0; j + 1 < R; j++)
        for (int c = 0; c + 1 < w_; c++) {
          const uint32_t k = b0 + j * w_ + c;
          m.tri(k, k + w_, k + w_ + 1), m.tri(k, k + w_ + 1, k + 1);
        }
    }
    sk.gar = 0;
  }
  if (L.skirt && tt != 3) {  // under a coat there is nothing to see of it
    n = 0;
    g[n++] = ring(.08f, .94f, 0, L.pants);
    g[n++] = ring(.02f, .965f, 0, L.pants);
    g[n++] = ring(-.06f, 1.04f, .010f, L.pants);
    for (float t : {.35f, .65f, .92f + .04f * sits, 1.12f + .20f * sits}) g[n++] = drape(t, .085f + .022f * t, L.pants * (t > 1.1f ? .9f : 1.f));
    for (int i = 1; i < n; i++) g[i].fo = .5f - .045f * i, g[i].rp = Q ? .009f * i : 0;
    sk.lap = Q ? n : 0;
    sk.ll = .42f;
    sk.cover = stands;
    sk.gar = G_SKIRT, sk.till = 1;
    sk.tube(g, n, sg + 2, 1, 2);
    sk.lap = 0, sk.cover = false, sk.gar = 0, sk.till = 0;
  }

  // ---- torso
  static const float VT[] = {-.125f, -.09f, -.04f, .03f, .10f, .18f, .26f, .33f, .39f, .43f, .462f, .488f, .508f},
                     VS[] = {-.13f, -.06f, .03f, .12f, .22f, .32f, .40f, .45f, .485f, .508f};
  const float *V = Q ? VT : VS;
  const int nv = Q ? 13 : 10;
  static Skin bod;  // stays as it is until the end, for what lies on it
  bod.mb = &m;
  float tv[36];     // height of each of its rows
  n = 0;
  const float hem = tuck ? .040f : (tt == 3 || tt == 4 || tt == 5 ? 0 : .080f * sits) + (tt == 0 ? (L.skirt ? -.02f : -.090f) : tt == 1 ? -.075f : tt == 2 || tt == 3 ? -.10f : tt == 4 ? -.17f : tt == 5 ? -.045f : tt == 6 ? -.055f : 0),
              lo = tt == 0 ? 1.03f : tt == 1 ? 1.08f : tt == 2 ? 1.07f : tt == 3 ? 1.08f : tt == 4 ? 1.05f : tt == 5 ? 1.12f : 1.06f,
              ex = tt == 5 ? .020f : tt == 0 ? .006f + .008f * (L.baggy > 1.3f && !tuck) : .010f;
  auto add = [&](Sec c, float v) {
    c.fo = tt == 5 ? .5f : .54f + .20f * expf(-(v - .10f) * (v - .10f) * 90) + .16f * smooth(.30f, .43f, v) + .12f * smooth(0, -.09f, v);
    if (Q && tt != 5) c.rp = .010f + .026f * smooth(.14f, -.10f, v) * (tt != 4);
    if (!L.fem && v > .15f && v < .44f) c.sq = std::max(c.sq, .30f);  // a man's chest is flat in front
    tv[n] = v, g[n++] = c;
  };
  if (tt == 3)
    for (float t : {.98f + .30f * sits, .72f + .14f * sits, .46f}) {
      tv[n] = -.10f - .40f * t;
      g[n] = drape(t, .108f * lerp(1.f, bk, .8f) + .014f * t, T * (t > .9f ? .85f : 1));
      g[n].fo = .22f, g[n++].rp = Q ? .020f : 0;
    }
  if (tt == 5 && Q) {
    const int K = 8;
    for (int i = 0; i <= K; i++) {
      float v = lerp(-.045f, .455f, (float)i / K);
      add(ring(v, lo, i && i < K ? .012f : .004f, T * .74f), v);
      if (i < K)
        for (float o : {.3f, .7f}) add(ring(v + .0625f * o, lo, ex, T * 1.03f), v + .0625f * o);
    }
    add(ring(.478f, 1.2f, .024f, T), .478f);
    add(ring(.520f, 1.25f, .030f, T), .520f);
    add(ring(.545f, 1.2f, .022f, T * .9f), .545f);
  } else {
    if ((tt == 1 || tt == 6) && Q) {  // ribbed waistband
      add(over(ring(hem - .012f, 1.03f, .004f, dk), hem), hem - .012f);
      add(over(ring(hem + .028f, 1.03f, .005f, dk), hem + .03f), hem + .028f);
    }
    for (int i = 0; i < nv; i++) {
      float v = std::max(V[i], hem + .012f * i * (V[i] < hem));
      if (i && V[i] < hem) continue;
      float r = ex;
      if (tt == 0) r += (.008f - .010f * lift) * smooth(.10f, -.10f, v) + (!tuck ? 0 : v < .06f ? -.003f : .011f * smooth(.19f, .10f, v));  // it falls a little over the belt
      if (tt == 1 || tt == 6) r += .014f * expf(-(v - .02f) * (v - .02f) * 180);
      if (tt == 4) r += .010f * smooth(.02f, -.17f, v);
      if (v > .47f) r *= .45f;
      add(over(ring(v, v > .47f ? lerp(lo, 1.f, .7f) : lo, r, T * (v < hem + .01f && tt != 3 ? .88f : 1)), v), v);
    }
    if ((tt == 2 && !L.open && (L.pat == 0 || L.pat == 4)) || tt == 6) {  // stand-up collar
      add(ring(.535f, 1.12f, .008f, T * .95f), .535f);
      add(ring(.548f, 1.05f, .003f, T * .8f), .548f);
    }
  }
  const uint8_t cloth = tt == 0 ? (shirt ? 60 : L.pat == 8 ? 45 : 30) : tt == 1 ? 30 : tt == 5 || tt == 6 ? 120 : tt == 2 ? (L.pat == 1 ? 90 : L.pat == 2 ? 112 : L.pat == 4 ? 120 : 60) : 75;
  static const uint8_t GT[] = {G_PULL, G_HOODIE, G_JACKET, G_COAT, G_SUIT, G_PUFFER, G_TRACK};
  bod.gar = (shirt ? (uint8_t)G_SHIRT : GT[tt]) | L.pat << 4;
  if (L.open && tt == 2) bod.gar = L.pat == 1 ? G_JACKET | 1 << 4 : G_JACKET | L.pat << 4;
  bod.till = 1 + tv[n - 1];
  bod.fab = sk.fab = cloth;
  bod.lap = tuck ? 0 : Q || stands ? stands && tt == 5 ? 9 : stands && Q && (tt == 1 || tt == 6) ? 8 : 6 : 0;
  bod.upright = upright, bod.cover = stands && !tuck, bod.hang = sk.hang, bod.first = sk.first, bod.parts = sk.parts;
  std::copy(sk.part, sk.part + sk.parts, bod.part);
  bod.lr = sk.lr + (L.skirt ? .008f : 0), bod.la[0] = sk.la[0], bod.la[1] = sk.la[1], bod.ld[0] = sk.ld[0], bod.ld[1] = sk.ld[1];
  bod.ll = tt == 3 ? .42f : .24f;
  bod.tube(g, n, sg + 2, tuck ? 0 : tt == 1 || tt == 6 ? 1 : 2, 1);
  const int nb = n;
  auto lay = [&](std::initializer_list<vec2> p, float w, vec3 col, float up) {  // a strap on the trunk along points of (height, u)
    vec2 q[16], z[16];
    int k = 0;
    for (vec2 o : p) {
      int i = 0;
      while (i < nb - 2 && tv[i + 1] < o.x) i++;
      q[k++] = {i + clampf((o.x - tv[i]) / (tv[i + 1] - tv[i]), 0, 1), o.y};
    }
    bod.band(q, k, w, col, up);
  };
  if (tuck && Q) {
    const vec3 lea = L.shoeT == 1 ? L.shoe * .9f : vec3{.030f, .022f, .017f};
    Sec c[] = {ring(.021f, 1.04f, .003f, lea * .7f), ring(.024f, 1.04f, .009f, lea), ring(.055f, 1.04f, .009f, lea), ring(.058f, 1.04f, .003f, lea * .7f)};
    sk.fab = 112;
    sk.tube(c, 4, sg + 2, 0, 0);
    const vec3 t = torso(.04f, L.fem);
    m.X = frame(hf, up, hr, pv + up * .0405f + hf * ((t.y + L.belly * .085f * expf(-.486f)) * 1.04f * bk + .0105f));
    m.st = S(0x9a9a98, M_METAL, .35f, 0, .9f);
    m.box({0, 0, 0}, {.0025f, .017f, .021f});
    m.X = mat4();
  }
  if ((L.wear & WR_APRON) && Q) {
    Sec c[] = {drape(.30f, .152f, L.trim), drape(.74f, .134f, L.trim)};
    bod.apron(7, c, 2, L.trim);
  }
  int jt = n - 1, bot = tt == 3 ? 2 : 0;
  if (tt == 0 && L.hero) bod.print(6, 8, .75f - .115f, .75f + .115f, Kit::tBoard);
  if (Q) {
    if (tt == 0) {
      Sec c[] = {ring(.500f, 1.06f, .006f, dk), ring(.512f, 1.06f, .007f, dk), ring(.517f, .72f, 0, dk)};
      if (!shirt) sk.gar = G_RIB, sk.tube(c, 3, sg), sk.gar = 0;
    } else if (tt == 4 || tt == 3) {
      int a = n - 6;
      const bool suit = tt == 4;
      const bool scarf = L.wear & WR_SCARF;
      if (!scarf) bod.ribbon(a - 1, jt - 1, .25f, .25f, .003f, suit ? .038f : .028f, suit ? vec3{.60f, .60f, .585f} : L.top2 * .8f);
      if (suit && !L.fem) bod.ribbon(a - 1, jt - 1, .25f, .25f, .013f, .012f, L.trim, .009f);
      if (!scarf)
        for (float o : {-1.f, 1.f}) bod.ribbon(a - 1, jt, .25f + o * .004f, .25f + o * .080f, suit ? .008f : .012f, suit ? .018f : .024f, T * .90f, .010f);
    } else if (L.open && tt != 1) {
      bod.ribbon(bot, jt, .25f, .25f, .030f, .050f, L.top2);
      for (float o : {-1.f, 1.f}) bod.ribbon(bot, jt, .25f + o * .038f, .25f + o * .085f, .006f, .012f, T * .80f, .008f);
    }
    // A collar that is turned down: from one point round the neck to the other. gap: how far it stands open in front, fall: how deep it lies on the shoulders, point: how much deeper in front
    const auto collar = [&](float gap, float top, float fall, float point, float off, vec3 col, bool under = false) {  // under: that of a shirt in a jacket, close to the neck
      const int K = Q == 2 ? 16 : gap > .5f ? 14 : 10;
      const float r0 = (L.fem ? .0440f : .0545f) * lerp(1.f, bk, .5f) * 1.13f + off;
      const vec3 lean = under ? sf * .005f : vec3{};  // the neck leans to the front
      vec3 p[4][17];
      for (int i = 0; i <= K; i++) {
        const float t = (float)i / K, a = lerp(gap, TAU - gap, t), sa = sinf(a), ca = cosf(a), e = std::min(t, 1 - t) * (TAU - 2 * gap), wing = under ? smooth(1.05f, .55f, e + gap) : 1, ht = top + .009f * (1 - ca), he = ht - fall * lerp(.4f, 1.f, wing) - point * expf(-e * e * 7);
        const vec3 d = sr * sa + sf * ca;
        const Sec c = ring(he, lo, ex * .6f, col);
        const float x = sa / len(c.a), y = ca / (len(c.b) * (ca > 0 ? c.f : c.k)), on = 1 / sqrtf(x * x + y * y), R = under ? r0 + lerp(.0015f, .013f, wing) : std::max(on + .011f, r0 + .013f);
        p[0][i] = lean + ch + nu * (ht - .026f - .36f) + d * (r0 - .004f), p[1][i] = lean + ch + nu * (ht - .36f) + d * (r0 + (under ? .001f : .003f)), p[2][i] = lean + c.c + d * R, p[3][i] = c.c + d * (std::max(on, r0 + .004f) + .0035f) - nu * .008f;
        if (under || i == 0 || i == K) p[3][i] = p[2][i];
      }
      const uint32_t b = (uint32_t)m.out->v.size();
      for (int j = 0; j < 4; j++)
        for (int i = 0; i <= K; i++) {
          vec3 nn = cross(p[j][std::min(i + 1, K)] - p[j][std::max(i - 1, 0)], p[std::min(j + 1, 2)][i] - p[std::max(std::min(j, 2) - 1, 0)][i]);
          const vec3 rad = p[1][i] - (ch + nu * .15f);
          nn = norm(nn);
          if (dot(nn, j ? rad + nu * .05f : nu) < 0) nn = -nn;
          sk.put(p[j][i], nn, {.2f + .03f * i, .04f * j}, col * (j == 3 ? .42f : j ? 1.f : .7f), M_CLOTH);  // the last row is its shadow on what lies under it
        }
      for (int j = 0; j < 3; j++)
        for (int i = 0; i < K; i++) {
          const uint32_t k = b + j * (K + 1) + i;
          m.tri(k, k + K + 1, k + K + 2), m.tri(k, k + K + 2, k + 1);
        }
    };
    if (shirt) {
      if (!tied) bod.ribbon(jt - 2, jt, .25f, .25f, .002f, .034f, L.skin * .92f, .004f, M_FLESH);
      collar(tied ? .14f : .40f, .528f, .042f, .034f, .002f, T * 1.04f);
    } else if (tt == 0 && L.pat == 6) {
      bod.ribbon(jt - 2, jt, .25f, .25f, .002f, .030f, L.skin * .92f, .004f, M_FLESH);
      collar(.38f, .522f, .036f, .022f, .002f, T);
    } else if (tt == 4)
      collar(.13f, .531f, .034f, .022f, .004f, vec3{.60f, .60f, .585f}, true), collar(.75f, .520f, .046f, .004f, .007f, T * .92f);
    else if (tt == 3)
      collar(.62f, .530f, .060f, .010f, .007f, T * .92f);
    else if (tt == 2 && (L.open || (L.pat && L.pat != 4)))
      collar(L.open ? .80f : .30f, .530f, .046f, .020f, .006f, T * .94f);
  }
  if ((tt == 1 || L.wear & WR_HOOD) && L.hatT != 5) {  // hood lying on the shoulders
    static const float H[][4] = {
        {.012f, .452f, .104f, .018f}, {.060f, .474f, .080f, .024f}, {.092f, .498f, .012f, .028f}, {.074f, .498f, -.060f, .040f}, {0, .474f, -.108f, .052f}};
    n = 0;
    for (int i = 0; i < 9; i++) {
      int k = i < 5 ? i : 8 - i;
      float sx = i < 4 ? 1.f : i > 4 ? -1.f : 0;
      vec3 c = ch + sr * (H[k][0] * sx) + nu * (H[k][1] - .36f) + sf * H[k][2];
      g[n].c = c;
      g[n].col = (L.wear & WR_HOOD ? L.hood : T) * (i == 4 ? .92f : 1);
      g[n].a = {H[k][3], 0, 0};
      n++;
    }
    for (int i = 0; i < 9; i++) {
      vec3 d = norm(g[std::min(8, i + 1)].c - g[std::max(0, i - 1)].c), o = norm(projPlane(nu, d));
      float r = g[i].a.x;
      g[i].a = norm(cross(d, o)) * r;
      g[i].b = o * r * .85f;
    }
    sk.tube(g, 9, Q ? 9 : 6);
    if (Q && tt == 1)
      for (float o : {-1.f, 1.f}) {
        vec3 nn = sf;
        m.st = S(0xdedace, M_CLOTH);
        m.cyl(ch + sr * (o * .034f) + nu * .10f + nn * .118f * bk, ch + sr * (o * .040f) - nu * .06f + nn * .150f * bk, .0035f, .0035f, 5);
      }
  }

  // Bags are sewn like clothes: rows of (height, half width, half depth, forward) in a frame with x across, y up, z the outer side.
  struct Row { float y, w, d, z, shade; };
  const auto sew = [&](const mat4 &X, std::initializer_list<Row> rows, vec3 col, uint8_t fab, float sq, float folds, int cap, float rp = 0) {
    Sec c[12];
    int k = 0;
    const vec3 ax{X.m[0], X.m[1], X.m[2]}, ay{X.m[4], X.m[5], X.m[6]}, az{X.m[8], X.m[9], X.m[10]}, o{X.m[12], X.m[13], X.m[14]};
    for (const Row &r : rows) c[k++] = {o + ay * r.y + az * r.z, ax * r.w, az * r.d, 1, 1, col * r.shade, M_CLOTH, sq, folds, rp};
    sk.fab = fab, sk.gar = 0, sk.till = 0;
    sk.tube(c, k, Q == 2 ? 20 : Q ? 14 : 8, cap, 1);
    sk.fab = cloth;
  };
  const int own = L.seed % 7;
  // ---- arms and hands
  vec3 slv = tt == 0 ? (L.longS ? L.top2 : L.skin) : T;
  const bool tee = tt == 0 && !(L.longS && len(L.top2 - L.top) < .02f);  // short sleeves, over bare arms or longer ones; else it is a shirt or a jersey
  Mat sm = tt == 0 && !L.longS ? M_FLESH : M_CLOTH;
  float am = lerp(1.f, bk, .6f) * (L.fem ? .88f : 1.f), wide = tt == 0              ? (L.longS ? tee ? 1.06f : 1.14f : .94f)
                                                               : tt == 5            ? 1.34f
                                                               : tt == 1 || tt == 6 ? 1.20f
                                                               : tt == 4            ? 1.12f
                                                                                    : 1.17f;
  Finish pal[C_N];
  pal[C_SKIN] = L.wear & WR_GLOVES ? S(L.glove, M_WEAR, .5f, 0, 60 / 255.f) : S(L.skin, M_FLESH, .55f);
  for (int q = 0; q < 2; q++) {
    vec3 sh = j[q ? J_SHR : J_SHL] - nu * .020f, el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f), a0 = sh + in * .040f;
    vec3 fd = norm(ha - el);
    n = 0;
    // the sleeve starts inside the trunk near the neck and bends over the shoulder, so that both are one line
    const float bent = 1 - dot(norm(el - a0), fd), top = am * (tt == 0 ? 1.12f : lerp(1.f, wide, .75f));
    const vec3 out = -in, s0 = out + nu * .35f, ad = norm(el - a0), d1 = norm(out * .9f + ad), s1 = norm(projPlane(s0, d1));
    Sec pre[2] = {{sh + in * .088f + nu * .010f, nu * (.040f * top), cross(nu, out) * (.050f * top), 1, 1, T}, {sh + in * .034f - nu * .010f, s1 * (.049f * top), cross(s1, d1) * (.056f * top), 1, 1, T, M_CLOTH, 0, .62f}};
    bool cuff = sm == M_CLOTH;
    auto sec = [&](float t, float r, float shd = 1, float x = 1) {
      const float fo = .56f + .14f * expf(-(t - .1f) * (t - .1f) * 20) + (.20f + .30f * bent) * expf(-(t - 1) * (t - 1) * 12) + .22f * smooth(1.6f, 1.9f, t);
      l[n++] = {t, r * am * wide * x * (tee && t < .75f ? .90f : 1), 1, 1, slv * shd, sm, tt == 5 ? .5f : std::min(1.f, fo)};
    };
    sec(.13f, .0565f);
    if (Q) sec(.32f, .0570f);
    sec(.55f, .052f);
    if (tt == 5 && Q) {
      for (float t : {.66f, .80f, .94f, 1.08f, 1.24f, 1.40f, 1.56f, 1.72f, 1.86f}) {
        sec(t - .05f, .044f, .76f, .93f);
        sec(t + .02f, .046f, 1.03f, 1.05f);
      }
      sec(1.95f, .034f, .8f);
    } else {
      if (Q) sec(.80f, .047f);
      sec(1.0f, .044f, 1, 1.03f);
      if (Q) sec(1.2f, .044f, .97f);
      sec(1.45f, .041f);
      sec(1.75f, .035f, 1, cuff ? 1.12f : 1);
      if (cuff && Q) {
        sec(1.88f, .032f, 1, 1.18f);
        sec(1.90f, .030f, .8f, 1.0f);
      }
      if (cuff) sec(1.985f, .0290f, .8f, 1.02f);
      else sec(1.90f, .0300f, 1, .95f), sec(2.0f, .0220f, 1, .90f);  // runs into the hand
    }
    sk.fab = cloth, sk.till = 1;
    sk.gar = tt == 5 ? 0 : tt == 1 || tt == 6 ? G_KNIT : tt == 0 ? (shirt ? G_CUFFED | L.pat << 4 : G_KNIT | (tee ? 0 : L.pat) << 4) : G_SLEEVE | (tt == 4 ? 6 : tt == 3 ? 0 : L.pat) << 4;
    limb(sk, a0, el, ha, s0, s0, l, n, Q == 2 ? 16 : Q ? 11 : 7, 1, cuff ? 2 : 0, pre, tee ? 0 : 2, Q && cuff && tt != 5 ? .022f : 0);
    if (L.stripes && Q && tt != 0)
      for (float o : {-.03f, .03f}) sk.ribbon(1, n, o, o, .006f, .006f, L.trim);
    if (tee) {
      n = 0;
      float z = L.baggy > 1.3f ? 1.f : .6f;
      for (vec2 v : {vec2{.13f, .0610f}, vec2{.34f, .0655f + .003f * z}, vec2{.56f, .0670f + .006f * z}, vec2{.70f + .1f * z, .0690f + .008f * z}})
        l[n++] = {v.x, v.y * am, 1, 1.06f, T * (v.x > .7f ? .88f : 1), M_CLOTH, .70f};
      sk.gar = G_SHORT | L.pat << 4;
      limb(sk, a0, el, ha, s0, s0, l, n, Q == 2 ? 18 : Q ? 12 : 8, 1, 2, pre, 2, Q ? .030f : 0);
    }
    sk.gar = 0, sk.till = 0;
    vec3 pm = j[q ? J_PMR : J_PML] - ha;
    float pl = len(pm), grip = sat((pl - .075f) / .04f);
    if (pl < .05f || pl > .135f) {
      pm = restPalm(fd, sf, nu, q);
      grip = 0;
    } else
      pm = pm / pl;
    if (L.bag > 1 && L.bag < 4 && q) grip = 1;
    if (L.hold && !q) grip = 0;
    vec3 hx = projPlane(fd, pm);
    if (len(hx) < .15f) hx = projPlane(-nu, pm);
    hx = norm(hx);
    if (!(s.hid >> q & 1)) stamp(m, handMesh(L.hold == 2 && !q ? 2 : grip > .5f, Q), frame(hx, -pm, q ? cross(-pm, hx) : cross(hx, -pm), ha, (L.fem ? .93f : 1.03f) * (L.wear & WR_GLOVES ? 1.07f : 1.f)), pal);
    if (L.hold == 1 && !q) {
      m.X = frame(hx, -pm, cross(hx, -pm), ha);
      m.st = S(0x2a2c34, M_PLAIN, .4f);
      m.roundBox({.076f, -.022f, .003f}, {PHONE.x, PHONE.y, PHONE.z}, .0035f);
      m.st = S(0x101218, M_PLAIN, .12f, .05f);
      m.box({.076f, -.0262f, .003f}, {PHONE.x - .004f, .0005f, PHONE.z - .003f});
      m.X = mat4();
    }
    if (L.hold == 2 && !q) {
      vec3 c = ha + hx * .06f + pm * .045f;
      m.st = S(0x2f5fa8, M_PLAIN, .6f);
      m.cyl(c - vec3{0, .05f, 0}, c + vec3{0, .055f, 0}, .028f, .037f, 12);
      m.st = S(0xf2efe6, M_PLAIN, .5f);
      m.cyl(c + vec3{0, .055f, 0}, c + vec3{0, .064f, 0}, .040f, .038f, 12);
    }
    if (q && (L.bag == 2 || L.bag == 3)) {
      vec3 h = ha + hx * .085f + pm * .02f, f = norm(flat(hf)), e = L.fem ? vec3{0, .05f, 0} : vec3{};
      if (const float up_ = smooth(-.16f, -.02f, dot(ha - ch, up)); up_ > 0) h = lerp(h, el + (ha - el) * .22f - vec3{0, .045f, 0}, up_);  // the hand is up: it hangs in the crook of the arm
      m.X = mTrans(h) * mQuat(qbasis(f, {0, 1, 0}));
      const mat4 X = frame(f, {0, 1, 0}, cross(f, {0, 1, 0}), h + e);
      const auto handle = [&](float w, float top, float y, float z, float r, vec3 col, Mat mt) {  // two loops from the rim up into the hand
        m.st = S(col, mt, .8f);
        for (float o : {-1.f, 1.f}) {
          const vec3 a = e + vec3{-w, y, o * z}, b{-top, -.006f, o * .006f}, c{top, -.006f, o * .006f}, d = e + vec3{w, y, o * z};
          m.cyl(a, b, r, r, Q ? 5 : 3, false), m.cyl(b, c, r, r, Q ? 5 : 3, false), m.cyl(c, d, r, r, Q ? 5 : 3, false);
        }
      };
      if (L.bag == 2) {
        if (own < 3) {  // of paper, with a flat bottom
          const vec3 kraft = own ? vec3{.47f, .39f, .30f} : L.bagC;
          sew(X, {{-.105f, .140f, .052f, 0, 1}, {-.13f, .141f, .050f, 0, 1}, {-.24f, .141f, .058f, 0, .98f}, {-.36f, .140f, .064f, 0, .96f}, {-.385f, .138f, .064f, 0, .86f}}, kraft, 120, .93f, .60f, 2, .05f);
          handle(.055f, .028f, -.11f, .046f, .0032f, kraft * .8f, M_PLAIN);
        } else if (own < 5) {  // the soft one everybody brings along
          const vec3 col = own == 3 ? vec3{.62f, .58f, .48f} : L.bagC;
          sew(X, {{-.160f, .165f, .016f, .002f, 1}, {-.185f, .168f, .028f, 0, 1}, {-.26f, .166f, .058f, -.002f, 1}, {-.35f, .160f, .070f, .003f, .96f}, {-.415f, .146f, .062f, 0, .9f}, {-.430f, .118f, .042f, 0, .75f}}, col, 75, .45f, .86f, 2, .14f);
          handle(.075f, .030f, -.17f, .014f, .0065f, col * .85f, M_CLOTH);
        } else {  // thin, full of groceries
          const vec3 col = own == 5 ? vec3{.66f, .67f, .66f} : vec3{.34f, .37f, .40f};
          sew(X, {{-.012f, .020f, .012f, 0, .9f}, {-.060f, .042f, .016f, 0, .95f}, {-.13f, .105f, .034f, 0, 1}, {-.20f, .142f, .064f, .004f, 1}, {-.29f, .150f, .086f, -.004f, 1}, {-.36f, .128f, .080f, .003f, .95f}, {-.395f, .080f, .048f, 0, .85f}}, col, 120, .22f, .92f, 1, .22f);
        }
      } else if (own < 3) {  // stiff leather
        m.st = S(L.bagC, M_PLAIN, .45f);
        m.roundBox({0, -.180f, 0}, {.198f, .138f, .038f}, .014f);
        m.st = S(0xa88a4a, M_METAL, .35f, 0, .9f);
        for (float o : {-.11f, .11f}) m.box({o, -.085f, .0f}, {.009f, .010f, .040f});
        m.st = S(0x1a1a1c, M_PLAIN, .5f);
        m.box({0, -.012f, 0}, {.055f, .008f, .011f});
        for (float o : {-.048f, .048f}) m.box({o, -.03f, 0}, {.007f, .022f, .010f});
      } else {  // a soft one for the laptop, with a flap in front
        const uint8_t fab = own < 5 ? 112 : 60;
        sew(X, {{-.075f, .185f, .022f, 0, .9f}, {-.090f, .196f, .040f, 0, 1}, {-.18f, .200f, .052f, 0, 1}, {-.30f, .198f, .054f, 0, .95f}, {-.335f, .188f, .044f, 0, .8f}}, L.bagC, fab, .80f, .74f, 1, .05f);
        sew(X, {{-.070f, .187f, .030f, .006f, 1}, {-.090f, .199f, .044f, .008f, 1.08f}, {-.17f, .201f, .054f, .008f, 1.08f}, {-.245f, .198f, .054f, .009f, 1.05f}, {-.250f, .190f, .046f, .006f, .7f}}, L.bagC, fab, .80f, .62f, 1);
        handle(.070f, .040f, -.08f, .020f, .0068f, L.bagC * .7f, M_PLAIN);
      }
      m.X = mat4();
    }
  }

  // ---- neck and head
  vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw)), rt = cross(fw, hu), nx = norm(projPlane(sr, hu)), nz = cross(hu, nx);
  float nr = (L.fem ? .0440f : .0545f) * lerp(1.f, bk, .5f);
  {
    Sec c[] = {{ch + nu * .115f, sr * (nr * 1.25f), sf * (nr * 1.2f), 1, 1, L.skin * .88f, M_FLESH},
               {ch + nu * .155f - sf * .004f, sr * nr, sf * nr, 1, 1.05f, L.skin * .92f, M_FLESH},
               {lerp(j[J_NECK], hd, .30f) - fw * .012f, nx * nr, nz * nr, 1, 1.0f, L.skin * .95f, M_FLESH},
               {hd - hu * .060f - fw * .014f, nx * (nr * 1.04f), nz * (nr * 1.02f), 1, 1.02f, L.skin * .95f, M_FLESH},
               {hd - hu * .025f - fw * .010f, nx * (nr * .9f), nz * (nr * .9f), 1, 1.1f, L.skin * .95f, M_FLESH}};
    sk.tube(c, 5, Q ? 14 : 7, 0, 0);
  }
  const uint32_t id = (L.seed + 1) * 2654435761u;
  auto some = [&](int bit, float r) { return ((id >> bit & 15) / 7.5f - 1) * r * (L.town ? 1.7f : 1.f); };
  const float hc = std::max(L.hair.x, std::max(L.hair.y, L.hair.z));
  // the templates are a little tall; real heads go seven and a half times into the body
  mat4 X = frame(fw * ((L.fem ? .925f : .97f) + some(12, .018f)), hu * ((L.fem ? .885f : .93f) + some(16, .022f)), rt * ((L.fem ? .935f : .985f) + some(20, .025f)), hd);
  pal[C_FACE] = faceFinish(L);
  pal[C_EAR] = S(lerp(L.skin, vec3{L.skin.x, L.skin.y * .80f, L.skin.z * .78f}, .5f), M_FLESH, .55f);
  pal[C_WHITE] = S(0xe6e0d8, M_PLAIN, .4f);
  const vec3 hair = L.hair * std::min(1.f, .60f / (hc + 1e-4f));  // white hair would burn out in the sun
  pal[C_HAIR] = S(hair, M_HAIR);
  pal[C_HAT] = S(L.hat, M_CLOTH, .92f);
  pal[C_HAT2] = L.hatT == 6 ? S({.022f, .022f, .026f}, M_PLAIN, .28f) : S(L.hat * (L.hatT == 4 ? .4f : .75f), M_CLOTH, .9f);
  pal[C_TRIM] = L.hatT == 6 ? S(0xc9a24a, M_METAL, .3f, 0, .9f) : S(L.hat, M_CLOTH, .9f);
  if (L.hatT == 1 || L.hatT == 2) pal[C_HAT] = S(L.hat, M_WEAR, .5f, 0, (L.hatT == 1 ? 127 : 125) / 255.f), pal[C_HAT2] = S(L.hat * .85f, M_WEAR, .5f, 0, 60 / 255.f);
  if (L.hatT == 3 || L.hatT == 4) pal[C_HAT] = S(L.hat, M_WEAR, .5f, 0, 75 / 255.f);
  if (L.hatT == 7 || L.hatT == 11) pal[C_HAT] = S(L.hat, M_PLAIN, .35f);
  if (L.hatT == 11) pal[C_HAT2] = S(0x17181a, M_PLAIN, .4f);
  if (L.hatT > 8 && L.hatT != 11) pal[C_HAT] = S(L.hat, M_WEAR, .5f, (L.hatT == 10 ? 1 << 4 : 2 << 4) / 255.f, 60 / 255.f);  // pleats and folds: garment()
  pal[C_TIP] = S(lerp(L.hair, vec3{.62f, .48f, .30f}, .30f), M_HAIR);
  stamp(m, headMesh(Q, L.fem, L.town ? std::min(L.face, HEADS - 1) : L.face & 7), X, pal, {L.beard == 2 ? .010f : 0, L.beard == 1 ? .006f : 0}, L.town ? vec2{(float)(L.town & 15), (float)(L.town >> 4)} : vec2{0, 0});
  if (L.hatT != 5 && (L.hatT < 9 || L.hatT == 11) && L.hairT != 3 && L.hairT != 22) stamp(m, hairMesh(L.hairT, L.hatT > 0, !Q, L.town && L.fem && !L.hatT && !(L.hairT == 2 || L.hairT == 7 || L.hairT == 10) ? (L.seed * 7 + L.town) & 3 : 0), X, pal);
  if (L.hatT == 2 && L.capBack)
    stamp(m, hatMesh(2, Q), X * frame({-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, {.004f, .008f, 0}), pal);
  else if (L.hatT)
    stamp(m, hatMesh(L.hatT, Q), X, pal);
  if (L.hatT == 9) {  // its ends, wound round the neck and tucked in
    // height at the sides, half width, depth in front and behind, how much lower it hangs in front
    static const float W[][5] = {{.455f, .130f, .118f, .070f, .065f}, {.462f, .140f, .130f, .075f, .065f}, {.478f, .138f, .133f, .078f, .055f}, {.494f, .124f, .122f, .078f, .042f}, {.505f, .104f, .104f, .074f, .030f}, {.512f, .084f, .084f, .066f, .020f}, {.514f, .068f, .066f, .055f, .014f}};
    const float by = lerp(1.f, bk, .6f), out = tt == 0 ? 0 : .010f;
    Sec c[7];
    for (int i = 0; i < 7; i++) {
      const float *q = W[i];
      c[i] = {ch + nu * (q[0] - .36f), sr * (q[1] * by + out), sf - nu * (q[4] / q[2]), q[2] * by + out, q[3] * by, L.hat * (i && i < 6 ? 1.f : .7f), M_CLOTH};
      c[i].fo = .30f, c[i].rp = i > 1 && i < 5 ? .014f : 0;
    }
    sk.fab = 60, sk.gar = 2 << 4;
    sk.tube(c, 7, Q ? 22 : 8, 0, 0);
    sk.gar = 0;
  }
  if (Q) {
    m.X = X;
    if (L.glasses && !(L.shades() && indoorsAt(s.j[J_HEAD]))) {  // nobody wears dark ones in a room
      const bool rose = L.glasses == 6, dark = L.shades(), wire = L.glasses == 1 || L.glasses > 4;  // 6: gear.h
      const vec3 rim = rose ? vec3{.62f, .44f, .16f} : wire ? vec3{.42f, .40f, .38f} : L.glasses == 3 ? vec3{.20f, .11f, .06f} : vec3{.07f, .07f, .08f};
      const float w = wire ? (dark ? .0013f : .0009f) : .0019f, veil = L.hatT == 9 ? .0085f : 0;
      m.st = S(rim, M_PLAIN, .3f);
      for (float o : {-1.f, 1.f}) {
        vec3 was;
        const int n = 14;
        for (int i = 0; i <= n; i++) {
          const float a = TAU * i / n, ca = cosf(a), sa = sinf(a), y = .012f + (rose ? .0205f * sa : .0165f * sgn(sa) * powf(fabsf(sa), .75f)), z = .0325f + (rose ? .0205f * ca : .0225f * sgn(ca) * powf(fabsf(ca), .75f));
          const vec3 p{.0985f - z * z * 3.2f, y, o * z};
          if (i) m.cyl(was, p, w, w, 4, false);
          was = p;
        }
        m.cyl({.0885f, .019f, o * .055f}, {.066f, .018f, o * (.0745f + veil)}, w * 1.2f, w * 1.2f, 4, false);
        m.cyl({.066f, .018f, o * (.0745f + veil)}, {-.012f, .016f, o * (.0755f + veil * 1.6f)}, w * 1.2f, w * 1.2f, 4, false);
        if (dark) {
          m.st = S(rose ? 0xf07aa0 : 0x101114, M_PLAIN, .12f);
          m.ball({.0935f, .012f, o * .0325f}, {.0030f, rose ? .0198f : .0160f, rose ? .0198f : .0220f}, 12, 6);
          m.st = S(rim, M_PLAIN, .3f);
        }
      }
      vec3 b0{.0980f, .0165f, -.0115f};
      for (vec3 b1 : {vec3{.1010f, .0195f, -.004f}, vec3{.1010f, .0195f, .004f}, vec3{.0980f, .0165f, .0115f}}) m.cyl(b0, b1, w * 1.15f, w * 1.15f, 4, false), b0 = b1;
    }
    if (L.phones) {
      m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
      vec3 a{-.01f, .0f, .088f};
      for (int i = 0; i < 10; i++) {
        float t = PI * (i + 1) / 10;
        float r = L.hatT == 1 || L.hairT == 2 ? 1.12f : 1;
        vec3 b{-.01f, .152f * sinf(t) * r, .088f * cosf(t) + 0.f};
        m.cyl(a, b, .005f, .005f, 5, false);
        a = b;
      }
      for (float o : {-1.f, 1.f}) {
        m.st = S(0x17171a, M_PLAIN, .6f);
        m.cyl({-.008f, .002f, o * .076f}, {-.008f, .002f, o * .098f}, .034f, .030f, 12);
        m.st = S(L.trim, M_PLAIN, .4f);
        m.cyl({-.008f, .002f, o * .098f}, {-.008f, .002f, o * .101f}, .018f, .016f, 10);
      }
    }
    m.X = mat4();
  }

  // ---- extras
  if (L.wear) {
    const int w = L.wear;
    auto band = [&](float v0, float v1, float lo_, float ex_, vec3 col) {
      Sec c[] = {ring(v0, lo_, ex_ - .003f, col * .8f), ring(v0 + .004f, lo_, ex_, col), ring(v1 - .004f, lo_, ex_, col),
                 ring(v1, lo_, ex_ - .003f, col * .8f)};
      sk.tube(c, 4, sg + 2, 0, 0);
    };
    auto front = [&](float v) {
      vec3 t = torso(v, L.fem);
      return t.y * lo * bk + ex + L.belly * .092f * lo * bk * expf(-(v - .13f) * (v - .13f) * 60);
    };
    auto on = [&](float x, float v, float z) { return pv + up * std::min(v, .36f) + nu * std::max(0.f, v - .36f) + sr * x + sf * (z * front(v)); };
    if (w & WR_VEST) {
      Sec c[11];
      int k = 0;
      sk.fab = 120;
      for (float v : {-.075f, -.02f, .06f, .14f, .22f, .30f, .37f, .42f, .455f, .478f, .492f}) c[k] = ring(v, lo * 1.03f, ex + (v > .47f ? .007f : .012f), {.80f, .27f, .03f}), c[k].fo = .62f, c[k++].rp = .012f;
      sk.tube(c, 11, sg + 2, 2, 2);
      if (Q) {
        for (float o : {-1.f, 1.f}) sk.ribbon(0, 10, .25f + o * .095f, .25f + o * .085f, .017f, .017f, {.62f, .64f, .62f});
        sk.ribbon(0, 9, .25f, .25f, .004f, .004f, {.12f, .12f, .10f});
      }
      band(.03f, .065f, lo * 1.03f, ex + .017f, {.62f, .64f, .62f});
    }
    if (w & WR_BUNKER) {  // yellow with silver in it: round hem and chest, cuffs and shins
      const vec3 lime{.62f, .70f, .06f}, bright{.70f, .72f, .72f};
      for (float y : {-.045f, .24f}) band(y, y + .062f, lo * 1.05f, ex + .012f, lime), band(y + .019f, y + .043f, lo * 1.06f, ex + .014f, bright);
      const auto cuff = [&](vec3 a, vec3 e, float t, float r_) {
        const vec3 d = norm(e - a), c = lerp(a, e, t);
        m.X = mat4();
        m.st = S(lime, M_CLOTH, .6f), m.cyl(c - d * .031f, c + d * .031f, r_, r_, Q ? 14 : 8, false);
        m.st = S(bright, M_PLAIN, .35f), m.cyl(c - d * .012f, c + d * .012f, r_ + .002f, r_ + .002f, Q ? 14 : 8, false);
      };
      for (int q = 0; q < 2; q++) cuff(j[q ? J_ELR : J_ELL], j[q ? J_HAR : J_HAL], .62f, .064f * L.scale), cuff(j[q ? J_KNR : J_KNL], j[q ? J_ANR : J_ANL], .55f, .098f * L.scale);
      if (Q) {  // FIRE across the shoulders
        static const float A[][5] = {{0, 0, 0, 0, 1}, {0, 0, 1, .62f, 1}, {0, 0, .52f, .5f, .52f}, {1, 0, 0, 0, 1}, {2, 0, 0, 0, 1}, {2, 0, 1, .52f, .94f}, {2, .52f, .94f, .52f, .58f}, {2, 0, .5f, .52f, .58f}, {2, .26f, .5f, .60f, 0}, {3, 0, 0, 0, 1}, {3, 0, 1, .62f, 1}, {3, 0, .52f, .5f, .52f}, {3, 0, 0, .62f, 0}}, at[] = {-.094f, -.030f, .004f, .070f};
        const float h_ = .070f, w_ = .0068f;
        const auto back = [&](float x, float y) {
          const float v = .345f + y * h_;
          const vec3 t = torso(v, L.fem) * bk;
          return on(x, v, 0) - sf * ((t.z * lo * sqrtf(std::max(.2f, 1 - powf(x / std::max(.05f, t.x * lo), 2))) + ex + .007f));
        };
        m.X = mat4(), m.st = S(bright, M_PLAIN, .35f);
        for (auto &a : A) {
          const float x0 = at[(int)a[0]] + a[1] * h_, x1 = at[(int)a[0]] + a[3] * h_, dx = x1 - x0, dy = (a[4] - a[2]) * h_, l = std::max(1e-4f, sqrtf(dx * dx + dy * dy)), nx = dy / l * w_, ny = -dx / l * w_ / h_;
          const vec3 p0 = back(x0 + nx, a[2] + ny), p1 = back(x0 - nx, a[2] - ny), p2 = back(x1 - nx, a[4] - ny), p3 = back(x1 + nx, a[4] + ny);
          m.quad(p1, p0, p3, p2);
        }
      }
    }
    if ((w & (WR_BELT | WR_POUCH)) && Q) {
      band(w & WR_BELT ? -.008f : .012f, w & WR_BELT ? .040f : .036f, tt == 0 ? 1.06f : 1.10f, ex + .012f, {.030f, .029f, .032f});
      mat4 B = frame(hf, up, hr, pv);
      vec3 t = torso(.02f, L.fem) * bk;
      m.X = B;
      if (w & WR_BELT) {
        m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
        m.box({t.y * 1.1f + .022f, .016f, 0}, {.004f, .017f, .024f});
        m.st = S(0x17171a, M_PLAIN, .45f);
        m.roundBox({.010f, -.055f, t.x * 1.1f + .036f}, {.038f, .078f, .017f}, .008f);
        m.st = S(0x0f0f11, M_PLAIN, .5f);
        m.roundBox({-.018f, .034f, t.x * 1.1f + .038f}, {.018f, .034f, .013f}, .004f);
        m.st = S(0x1c1c20, M_PLAIN, .5f);
        m.roundBox({-.035f, .018f, -t.x * 1.1f - .030f}, {.022f, .056f, .015f}, .004f);
        m.cyl({-.045f, .07f, -t.x * 1.1f - .030f}, {-.045f, .14f, -t.x * 1.1f - .030f}, .005f, .004f, 6);
        for (float o : {-1.f, 1.f}) m.roundBox({t.y * .9f + .016f, .008f, o * t.x * .62f}, {.012f, .026f, .024f}, .005f);
        m.roundBox({-t.z * 1.1f - .020f, .010f, .05f}, {.014f, .028f, .030f}, .005f);
      } else {
        m.st = S(L.bagC, M_CLOTH, .85f);
        m.X = mat4();
        sew(frame(-hr, up, hf, pv + hf * (t.y * 1.1f + .030f + L.belly * .05f)), {{.052f, .066f, .010f, 0, .85f}, {.040f, .090f, .028f, .004f, 1}, {-.005f, .102f, .036f, .008f, 1}, {-.036f, .086f, .028f, .004f, .95f}, {-.050f, .050f, .010f, 0, .8f}}, L.bagC, 120, .3f, .8f, 1, .08f);
        m.X = B;
        m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
        m.box({t.y * 1.1f + .062f + L.belly * .05f, .033f, 0}, {.002f, .002f, .058f});
      }
      m.X = mat4();
    }
    if ((w & WR_BADGE) && Q) {
      vec3 c = on(-.072f, .365f, .97f);
      m.X = frame(sf, nu, sr, c);
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      m.ball({0, 0, 0}, {.007f, .024f, .019f}, 8, 6);
      m.box({-.002f, -.002f, .144f}, {.004f, .006f, .026f});
      m.X = mat4();
    }
    if ((w & WR_PATCH) && Q)
      for (int q = 0; q < 2; q++) {
        vec3 a = j[q ? J_SHR : J_SHL], b = j[q ? J_ELR : J_ELL], d = norm(b - a), o = norm(projPlane(sr * (q ? 1.f : -1.f) + sf * .15f, d));
        m.X = frame(o, -d, cross(o, -d), lerp(a, b, .36f) + o * (.0535f * am * wide));
        m.st = S(0x24427e, M_CLOTH, .8f);
        m.ball({0, 0, 0}, {.006f, .036f, .029f}, 8, 6);
        m.st = S(0xd2aa48, M_CLOTH, .7f);
        m.ball({.003f, .004f, 0}, {.005f, .018f, .014f}, 7, 5);
        m.X = mat4();
      }
    if ((w & WR_TIE) && Q) {
      // It hangs from the knot straight down, over the chest and not along it.
      static const float D[] = {0, .028f, .070f, .175f, .270f, .375f, .410f}, W[] = {.015f, .009f, .015f, .021f, .025f, .029f, .003f}, H[] = {.010f, .007f, .005f, .005f, .005f, .005f, .004f};
      const vec3 k0 = on(0, .455f, 1.0f) + sf * .006f, dn = up.y > .5f ? norm(lerp(-up, vec3{0, -1, 0}, .85f)) : -up;
      Sec t[7];
      float z = 0;
      for (int i = 0; i < 7; i++) {
        vec3 p = k0 + dn * D[i];
        const float h = dot(p - pv, up), at = dot(p - pv, hf), need = front(clampf(h, -.1f, .45f)) + (i ? .013f : .006f);
        z = std::max(need, z - (i ? (D[i] - D[i - 1]) * .10f : 0));
        if (i > 1 && at < z) p += hf * (z - at);
        t[i] = {p, sr * W[i], sf * H[i], 1, 1, L.trim * (i == 1 ? .85f : 1.f)};
      }
      sk.tube(t, 7, 6);
    }
    if ((w & WR_BRASS) && Q) {
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      for (float v : {.02f, .11f, .20f, .29f})
        for (float o : {-1.f, 1.f}) m.ball(on(o * (.040f + .06f * v), v, 1.02f), {.0085f, .0085f, .0085f}, 7, 5);
      for (float o : {-1.f, 1.f}) {
        vec3 a = j[o > 0 ? J_SHR : J_SHL];
        const vec3 z = norm(sr - nu * (o * .42f)), y = cross(z, sf);  // along the slope of the shoulder
        m.X = frame(sf, y, z, a + nu * .044f - sr * (o * .040f));
        m.roundBox({0, 0, 0}, {.028f, .005f, .046f}, .004f);
        m.X = mat4();
      }
    }
    if ((w & WR_SCARF) && Q) {
      vec3 sc = L.top2;
      Sec c[] = {ring(.492f, 1.25f, .012f, sc * .8f), ring(.510f, 1.55f, .020f, sc), ring(.535f, 1.55f, .022f, sc), ring(.560f, 1.30f, .014f, sc * .9f),
                 ring(.566f, 1.10f, .004f, sc * .6f)};
      sk.tube(c, 5, sg, 0, 0);
      vec3 a = on(.030f, .47f, 1.10f), b = on(.045f, .28f, 1.10f), e = on(.050f, .10f, 1.10f);
      Sec t[] = {{a, sr * .030f, sf * .016f, 1, 1, sc}, {b, sr * .038f, sf * .010f, 1, 1, sc}, {e, sr * .040f, sf * .008f, 1, 1, sc * .9f}};
      sk.tube(t, 3, 8);
    }
    if ((w & WR_CAMERA) && Q) {
      const vec3 c = on(0, .20f, 1) + sf * .040f;
      for (float o : {-1.f, 1.f}) lay({{.215f, .25f - o * .045f}, {.30f, .25f - o * .058f}, {.38f, .25f - o * .068f}, {.44f, .25f - o * .085f}, {.475f, .25f - o * .125f}, {.495f, .25f - o * .20f}, {.505f, .25f - o * .32f}, {.505f, .25f - o * .5f}}, .007f, {.03f, .03f, .035f}, .013f);
      m.X = frame(sf, nu, sr, c);
      m.st = S(0x1a1a1e, M_PLAIN, .45f);
      m.roundBox({0, 0, 0}, {.024f, .036f, .064f}, .007f);
      m.st = S(0xa8acb2, M_METAL, .35f, 0, .8f);
      m.box({0, .038f, 0}, {.020f, .006f, .050f});
      m.st = S(0x101014, M_PLAIN, .3f);
      m.cyl({.02f, -.004f, .008f}, {.062f, -.004f, .008f}, .028f, .026f, 14);
      m.st = S(0x3a4a68, M_PLAIN, .1f);
      m.cyl({.0615f, -.004f, .008f}, {.063f, -.004f, .008f}, .020f, .020f, 12);
      m.X = mat4();
    }
  }

  // ---- bags worn on the body
  auto P3 = [&](float x, float y, float z) { return ch + sr * x + nu * y + sf * z; };
  float dp = bk * (tt == 5 ? 1.25f : tt == 0 ? 1.08f : 1.18f);
  if (L.bag == 1) {
    m.X = frame(sf, nu, sr, ch);
    const float b = -.110f * dp - .058f, big = own < 3 ? 1.f : own < 5 ? .88f : 1.10f;
    const mat4 X = frame(-sr, nu, -sf, ch + sf * b);  // z: away from the back
    const uint8_t fab = own & 1 ? 60 : 120;
    sew(X, {{-.290f * big, .095f, .030f, -.018f, .75f}, {-.275f * big, .125f, .058f, 0, .85f}, {-.225f * big, .140f, .078f, .010f, 1}, {-.10f, .144f * big, .084f, .012f, 1}, {.03f, .140f * big, .076f, .004f, 1}, {.095f * big, .118f, .056f, -.010f, 1}, {.128f * big, .080f, .030f, -.024f, .95f}, {.136f * big, .040f, .014f, -.030f, .8f}}, L.bagC, fab, .42f, .74f, 1, .06f);
    if (Q) {
      const float y = -.150f * big;
      sew(X, {{y - .100f, .078f, .020f, .060f, .8f}, {y - .085f, .098f, .042f, .066f, .95f}, {y - .02f, .108f, .050f, .070f, .97f}, {y + .055f, .104f, .044f, .068f, .97f}, {y + .078f, .088f, .022f, .062f, .8f}}, L.bagC * .92f, fab, .45f, .78f, 1, .08f);
      m.X = X;
      m.st = S(0x101114, M_PLAIN, .6f);  // zips and the loop to carry it by
      for (float o : {-1.f, 1.f}) m.cyl({o * .072f, y + .050f, .108f}, {o * .010f, y + .062f, .111f}, .0026f, .0026f, 4, false);
      for (float o : {-1.f, 1.f}) m.cyl({o * .035f, .118f * big, -.018f}, {o * .016f, .162f * big, -.022f}, .006f, .006f, 5, false);
      m.cyl({-.016f, .162f * big, -.022f}, {.016f, .162f * big, -.022f}, .006f, .006f, 5, false);
      if (own == 2 || own == 4) {  // a bottle in the net at the side
        m.st = S(own == 2 ? 0x5a6a74 : 0x2a2c30, M_PLAIN, .25f);
        m.cyl({.152f, -.255f * big, .012f}, {.150f, -.085f, .008f}, .031f, .031f, 12);
        m.cyl({.150f, -.085f, .008f}, {.150f, -.050f, .007f}, .018f, .017f, 10);
        sew(X, {{-.262f * big, .034f, .034f, .012f, .6f}, {-.165f * big, .037f, .037f, .012f, .75f}}, L.bagC, 45, 0, .5f, 1);
      }
    }
    m.X = mat4();
    for (float o : {-1.f, 1.f}) {
      const float R_ = .25f - o * .25f, f = .25f, k = .25f - o * .5f;  // u of this side, of the front and of the back
      lay({{.20f, lerp(R_, k, .55f)}, {.17f, lerp(R_, k, .15f)}, {.17f, lerp(R_, f, .30f)}, {.21f, lerp(R_, f, .48f)}, {.29f, lerp(R_, f, .56f)}, {.37f, lerp(R_, f, .55f)}, {.43f, lerp(R_, f, .50f)}, {.465f, lerp(R_, f, .30f)},
           {.476f, R_}, {.462f, lerp(R_, k, .32f)}, {.42f, lerp(R_, k, .50f)}, {.36f, lerp(R_, k, .56f)}}, .020f, L.bagC * .8f, .015f);
    }
  }
  if (L.bag == 4) {
    vec3 b = pv - hr * (.215f * bk) - up * .02f - hf * .02f;
    lay({{.476f, .02f}, {.462f, .09f}, {.42f, .165f}, {.34f, .235f}, {.25f, .30f}, {.16f, .365f}, {.07f, .42f}, {.02f, .455f}}, .012f, L.bagC * .7f, .007f);
    lay({{.476f, .02f}, {.462f, -.07f}, {.42f, -.155f}, {.34f, -.225f}, {.25f, -.29f}, {.16f, -.36f}, {.07f, -.42f}, {.02f, -.455f}}, .012f, L.bagC * .7f, .007f);
    const mat4 X = frame(hf, up, -hr, b);  // on his left hip, z outwards
    const uint8_t fab = own < 5 ? 112 : 60;
    if (own & 1) {  // round and soft
      sew(X, {{.085f, .085f, .012f, 0, .9f}, {.070f, .112f, .028f, 0, 1}, {.010f, .138f, .046f, .002f, 1}, {-.055f, .132f, .052f, .004f, 1}, {-.100f, .098f, .040f, .002f, .9f}, {-.118f, .058f, .018f, 0, .75f}}, L.bagC, fab, .18f, .84f, 1, .10f);
    } else {  // with a flap
      sew(X, {{.086f, .112f, .020f, 0, .9f}, {.070f, .124f, .034f, 0, 1}, {-.02f, .130f, .043f, 0, 1}, {-.080f, .126f, .042f, 0, .95f}, {-.100f, .110f, .028f, 0, .75f}}, L.bagC, fab, .62f, .74f, 1, .05f);
      sew(X, {{.090f, .114f, .026f, .004f, 1}, {.074f, .127f, .038f, .006f, 1.1f}, {.02f, .131f, .045f, .006f, 1.1f}, {-.030f, .124f, .045f, .006f, 1.05f}, {-.036f, .112f, .036f, .004f, .7f}}, L.bagC, fab, .62f, .60f, 1);
    }
    m.X = X;
    m.st = S(0xa88a4a, M_METAL, .35f, 0, .9f);
    m.box({0, own & 1 ? .072f : -.022f, own & 1 ? .030f : .052f}, {.012f, .007f, .003f});
    m.X = mat4();
  }
}

// ---- the board: deck with kicks and concave, grip, graphic, trucks, wheels ----
static const float DECK_Y = .105f, BOARD_HALF = .405f;
static void buildBoard(MB &m, vec4 graphic) {
  const int N = 26, K = 8;
  auto prof = [](float x) {
    float a = fabsf(x);
    return a > .245f ? powf((a - .245f) / .16f, 1.5f) * .062f : 0.f;
  };
  auto wid = [](float x) {
    float a = fabsf(x), e = .30f;
    return a > e ? .103f * sqrtf(std::max(0.f, 1 - powf((a - e) / (BOARD_HALF - e), 2.3f))) : .103f;
  };
  for (int side = 0; side < 2; side++)
    for (int i = 0; i < N; i++)
      for (int k = 0; k < K; k++) {
        float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
        float v0 = -1 + 2.f * k / K, v1 = v0 + 2.f / K;
        auto P = [&](float x, float v) { return vec3{x, DECK_Y + prof(x) + .007f * v * v - (side ? .012f : 0), v * wid(x)}; };
        vec3 a = P(x0, v0), b = P(x1, v0), c = P(x1, v1), d = P(x0, v1);
        if (side) {
          m.st = S({1, 1, 1}, M_SIGN, .3f, 0, 1);
          auto U = [&](vec3 p) { return vec2{lerp(graphic.x, graphic.z, p.x / (2 * BOARD_HALF) + .5f), lerp(graphic.y, graphic.w, p.z / .206f + .5f)}; };
          vec3 n{0, -1, 0};
          uint32_t q = m.vert(a, n, U(a));
          m.vert(b, n, U(b));
          m.vert(c, n, U(c));
          m.vert(d, n, U(d));
          m.tri(q, q + 1, q + 2);
          m.tri(q, q + 2, q + 3);
        } else {
          m.st = S(0x1a1a1c, M_GRIP, .95f);
          m.quad(d, c, b, a);
        }
      }
  m.st = S(0xd8a860, M_PLAIN, .6f);
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < N; i++) {
      float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
      vec3 a{x0, DECK_Y + prof(x0) + .007f, s * wid(x0)}, b{x1, DECK_Y + prof(x1) + .007f, s * wid(x1)}, dn{0, -.012f, 0};
      m.quad(a + dn, b + dn, b, a);
    }
  for (float s : {-.215f, .215f}) {
    m.st = S(0xb8bcc2, M_METAL, .3f, 0, .95f);
    m.box({s, DECK_Y - .018f, 0}, {.042f, .006f, .028f});
    m.box({s - sgn(s) * .008f, DECK_Y - .038f, 0}, {.018f, .02f, .016f});
    m.cyl({s, .030f, -.07f}, {s, .030f, .07f}, .012f, .012f, 8);
    m.st = S(0xf2efe6, M_PLAIN, .35f);
    for (float w : {-.086f, .086f}) {
      m.cyl({s, .0275f, w - .017f}, {s, .0275f, w + .017f}, .0275f, .0275f, 16);
      m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
      m.cyl({s, .0275f, w - .019f}, {s, .0275f, w + .019f}, .011f, .011f, 8);
      m.st = S(0xf2efe6, M_PLAIN, .35f);
    }
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    for (float a : {-.03f, .03f})
      for (float b : {-.018f, .018f}) m.box({s + a, DECK_Y + .002f, b}, {.004f, .0015f, .004f});
  }
}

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
  float &operator[](int i) { return v[i]; }
  float operator[](int i) const { return v[i]; }
};
static Pose restPose() {
  Pose p;
  p[P_CROUCH] = .15f;
  p[P_BEND] = .20f;
  p[P_TWIST] = .55f;
  p[P_HIPTW] = .12f;
  p[P_LX] = .20f;
  p[P_RX] = -.25f;
  p[P_LYAW] = .50f;
  p[P_RYAW] = .06f;
  p[P_ALX] = .14f;
  p[P_ALY] = -.46f;
  p[P_ALZ] = .12f;
  p[P_ARX] = -.12f;
  p[P_ARY] = -.47f;
  p[P_ARZ] = .10f;
  return p;
}
static float deckRise(float x) {
  float a = fabsf(x);
  return a > .245f ? powf((std::min(a, BOARD_HALF) - .245f) / .16f, 1.5f) * .062f : 0.f;
}
// Board frame: F toward the front (left) foot, U out of the deck, T = toe side. `body` is the up axis the rider balances around.
static Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt) {
  vec3 F = qrot(bq, {1, 0, 0}), U = qrot(bq, {0, 1, 0}), T = qrot(bq, {0, 0, 1});
  BodyIn b;
  vec3 top = board + U * DECK_Y;
  vec3 Bt = norm(projPlane(T, body)), Bf = norm(cross(body, Bt));
  if (dot(Bf, F) < 0) Bf = -Bf;
  auto foot = [&](const float *q, vec3 &an, vec3 &toe, vec3 &up) {  // pitching pivots on the ball or the heel; a standing foot follows the kick of the deck
    float on = smooth(.09f, .01f, fabsf(q[1])), r0 = deckRise(q[0] - .035f), r1 = deckRise(q[0] + .035f), rl = q[5] - on * atanf((r1 - r0) / .07f),
          sp = sinf(q[4]), cp = cosf(q[4]);
    vec3 d0 = norm(T * cosf(q[3]) + F * sinf(q[3])), n = norm(U * cosf(rl) + F * sinf(rl));
    d0 = norm(projPlane(d0, n));
    vec3 c = top + F * q[0] + U * (q[1] + on * (.006f + std::max(r0, r1) * .8f)) + T * q[2], d = d0 * cp + n * sp;
    up = n * cp - d0 * sp;
    float pv = q[4] < 0 ? .065f : -.105f;
    vec3 at = c + d0 * pv;
    an = at - d * (pv + .055f) + up * ANKLE;
    toe = an + d * .15f;
  };
  foot(&p.v[P_LX], b.anL, b.toeL, b.upL);
  foot(&p.v[P_RX], b.anR, b.toeR, b.upR);
  float cr = p[P_CROUCH], h = lerp(.845f, .36f, cr);
  vec3 mid = top + U * ANKLE;
  float ht = p[P_HIPTW], tw = p[P_TWIST], bd = p[P_BEND];
  b.up = norm(body - Bf * p[P_TILT] * .6f);
  b.hipR = norm(-Bf * cosf(ht) + Bt * sinf(ht));
  b.pelvis = mid + body * h - (Bt * cosf(ht) + Bf * sinf(ht)) * (.04f + .19f * cr) + Bf * p[P_SHX] + Bt * p[P_SHZ];
  for (int it = 0; it < 4; it++)
    for (int q = 0; q < 2; q++) {
      vec3 hp = b.pelvis + b.hipR * (q ? .095f : -.095f) - b.up * .03f, d = (q ? b.anR : b.anL) - hp;
      float l = len(d);
      if (l > .842f) b.pelvis += d * (1 - .842f / l);
    }  // never leave a foot out of reach
  vec3 fd = norm(Bt * cosf(tw * .8f) + Bf * sinf(tw * .8f));
  b.spine = norm(body * cosf(bd) + fd * sinf(bd) - Bf * p[P_TILT]);
  b.shR = norm(projPlane(-Bf * cosf(tw) + Bt * sinf(tw), b.spine));
  float g = sat(fabsf(p[P_GRAB])), go = sgn(dot(grabPt - board, T));
  bool rt = p[P_GRAB] > 0;
  vec3 gw = grabPt + T * (go * .024f) + U * .060f;  // wrist just outside the edge, fingers under the deck
  for (int it = 0; it < 6 && g > .01f; it++) {
    vec3 sh = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * SHOULDER + b.shR * (rt ? .185f : -.185f), d = gw - sh;
    float e = std::max(0.f, len(d) - .535f) * g;
    d = norm(d);
    b.pelvis += d * (e * .55f);
    b.spine = norm(b.spine + projPlane(d, b.spine) * (e * 1.5f));
    b.shR = norm(projPlane(b.shR + d * (rt ? e : -e), b.spine));
  }  // the body folds until the arm is long enough
  {
    vec3 f = norm(cross(body, b.shR)), v = norm(projPlane(look, body));
    float a = atan2f(dot(cross(v, f), body), dot(f, v)), m = clampf(a, -1.25f, 1.25f);
    b.look = norm((f * cosf(m) + cross(f, body) * sinf(m)) * len(projPlane(look, body)) + body * dot(look, body));
  }  // the neck only turns so far
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * SHOULDER, sl = ch - b.shR * .185f, sr = ch + b.shR * .185f;
  b.haL = sl + Bf * p[P_ALX] + body * p[P_ALY] + Bt * p[P_ALZ];
  b.haR = sr + Bf * p[P_ARX] + body * p[P_ARY] + Bt * p[P_ARZ];
  if (g > .01f) {
    vec3 &ha = rt ? b.haR : b.haL;
    ha = lerp(ha, gw, g);
    if (g > .5f) (rt ? b.pmR : b.pmL) = T * (-go * .118f);
  }
  vec3 tl = norm(b.toeL - b.anL), trr = norm(b.toeR - b.anR);
  b.kneeL = projPlane(tl, U) - Bf * .12f + body * .1f;
  b.kneeR = projPlane(trr, U) + Bf * .02f + body * .1f;
  b.elbL = -Bt * .7f - body * .7f + Bf * .35f;
  b.elbR = -Bt * .7f - body * .7f - Bf * .35f;
  return solveBody(b);
}

// Elbows, forearms and hands stay outside the clothes, whatever a pose asks for. pocket: the hands themselves may go in.
static void clearArms(Skel &k, const Look &L, bool pocket = false) {
  static const float LO[] = {1.03f, 1.08f, 1.07f, 1.08f, 1.05f, 1.12f, 1.06f}, EX[] = {.008f, .012f, .012f, .014f, .012f, .022f, .012f}, SL[] = {.040f, .048f, .048f, .049f, .045f, .056f, .048f};
  vec3 *j = k.j;
  const float sc = L.scale, lo = LO[L.topT] * L.bulk, ex = EX[L.topT], sl = SL[L.topT] * (L.fem ? .9f : 1.f);
  const vec3 pv = j[J_PELVIS], up = norm(j[J_CHEST] - pv), hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]);
  // how far p has to go to be r clear of the trunk, and which way
  const auto inside = [&](vec3 p, float r, vec3 &way) {
    const vec3 d = (p - pv) * (1 / sc);
    const float y = dot(d, up);
    if (y < -.17f || y > .43f) return 0.f;
    const vec3 rt = norm(lerp(hr, sr, smooth(0, .34f, y))), f = norm(cross(up, rt)), w = torso(y, L.fem);
    const float x = dot(d, rt), z = dot(d, f), A = w.x * lo + ex + r, B = (z > 0 ? w.y + L.belly * .085f * expf(-(y - .13f) * (y - .13f) * 60) : w.z) * lo + ex + r, m = sqrtf(x * x / (A * A) + z * z / (B * B));
    if (m >= 1) return 0.f;
    const vec3 o = rt * (x / (A * A)) + f * (z / (B * B) + (z > 0 ? .5f : 0));  // rather forward than round the side
    way = norm(o);
    return (1 - m) * (fabsf(dot(way, f)) * B + fabsf(dot(way, rt)) * A) * smooth(.43f, .36f, y) * smooth(-.17f, -.12f, y);
  };
  for (int q = 0; q < 2; q++) {
    const int a = q ? J_SHR : J_SHL;
    vec3 &el = j[a + 1], &ha = j[a + 2], was = ha, pole = el - (j[a] + ha) * .5f, way;
    if (len(pole) < .01f) pole = sr * (q ? .02f : -.02f) - up * .01f;
    bool any = false;
    for (int it = 0; it < 4; it++) {
      vec3 push{};
      float worst = .003f;
      for (float t : {.30f, .55f, .80f, 1.05f, 1.25f}) {
        if (pocket && t > .5f) break;
        if (const float d = inside(el + (ha - el) * t, lerp(sl, .026f, sat(t)), way); d > worst) worst = d, push = way * (d * sc / std::max(t, .6f));
      }
      const float e = std::max(inside(el, sl, way), 0.f);
      if (e > .003f) pole += way * ((e - .003f) * 3 + .02f * sat((e - .003f) * 60));
      if (worst <= .003f && e <= .003f) break;
      any = true;
      ha += push;
      el = ik2(j[a], ha, UARM * sc, FARM * sc, pole);
    }
    if (any) j[q ? J_PMR : J_PML] += ha - was;
  }
}
// ---- walking, jogging, sprinting ----
// The floor across one stance. Sample ahead and behind, independent of the swinging leg.
struct RunFloor {
  vec3 slope{}, axis{};
  float grade = 0, tread = 0, x = 0, phase = 0, base = 0, rise = 0, length = 0;
  bool moving = false;

  void sample(vec3 p, vec3 f) {
    const vec3 a = p - f * .40f, b = p + f * .40f;
    const Ground lo = W.ground(a.x, a.z, p.y + .36f), hi = W.ground(b.x, b.z, p.y + .36f);
    grade = clampf((hi.y - lo.y) / .80f, -.60f, .60f);
    const vec3 n = lo.n + hi.n;
    slope = -flat(n) / std::max(1.5f, n.y);
    slope += f * (grade - dot(slope, f));
    if (W.arcades.empty() || (lo.n.y > .98f && hi.n.y > .98f)) return;
    for (auto paths : W.arcades) {
      const Mall &mall = *paths->mall;
      for (auto &g : mall.galleries) {
        if (g.kind != Mall::Gallery::STEPS && g.kind != Mall::Gallery::PAIR) continue;
        const vec3 start = mall.world(g.a), along = mall.world(g.b) - start, u = norm(along), q = p - start;
        const float s = dot(q, u), z = dot(q, vec3{-u.z, 0, u.x}), w = len(along);
        if (s < -.42f || s > w + .42f || fabsf(z) > g.half || fabsf(q.y - mall.roof * sat(s / w)) > .28f) continue;
        axis = u, x = s, length = w, rise = mall.roof, base = -q.y;
        moving = g.kind == Mall::Gallery::PAIR;
        tread = w / g.steps(rise);
        if (moving && mall.open(Mall::HALL)) phase = fmodf(gTime * Mall::beltSpeed, tread) * (z < 0 ? -1 : 1);
        return;
      }
    }
  }

  // Leave room for the toe on the way up and the heel on the way down.
  vec3 step(vec3 at, float scale) const {
    const float s = x + dot(axis, at), left = floorf((s + phase) / tread) * tread - phase;
    if (!moving && (s < 0 || s >= length)) return {0, base + (s < 0 ? 0 : rise), 0};
    const float y = moving ? Mall::Gallery::beltHeight(left, tread, length, rise) : (left + tread) * rise / length;
    return axis * (left + .5f * tread - .046f * scale - s) + vec3{0, base + y, 0};
  }

  vec3 stairs(vec3 ankle, vec3 plant, vec3 dir, float scale, float d, float h, float travel, bool leaving) const {
    const vec3 delta = step((plant + dir * .066f) * scale, scale) / scale;
    if (travel <= 0) return ankle + delta;
    // Lift before moving past the nosing. On landing bring the heel over it first.
    const float roll = leaving ? .197f * (1 - h) - .071f * d + .00084f : 0;
    const vec3 foot = lerp(plant + delta + dir * roll, ankle, smooth(.105f, .58f, travel));
    const float low = delta.y + (leaving ? .071f * h - .197f * d : ANKLE * h - .125f * d);
    const float peak = moving ? .032f + .62f * tread * rise / length : tread * rise / length;
    const float high = dot(slope, foot) + peak / scale + clampf(ankle.y, .27f, .31f);
    vec3 a = flat(foot);
    a.y = std::min(.556f + .56f * dot(a, a), lerp(low, high, smooth(0, .37f, travel)));
    return a;
  }
};
struct Move {
  float phase = 0, speed = 0, dir = 0, lean = 0, acc = 0, crouch = 0, tired = 0;
  const RunFloor *floor = nullptr;
  bool carrying = false;
};  // dir: way of travel relative to the facing (strafing, backing up); lean: sideways into a turn; acc: -1 braking .. 1 setting off
// Metres per pair of steps, walking or sidestepping.
static float strideOf(float v) {
  static const float T[][2] = {{0, 1.32f}, {1.6f, 1.32f}, {2.4f, 1.72f}, {3.9f, 2.45f}, {5.5f, 3.2f}, {7.2f, 3.9f}, {9, 4.5f}};
  return v < 1.6f ? 1.32f : curve(T, 7, v);
}
static vec3 shoulderAt(const BodyIn &b, int q) { return b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * SHOULDER + b.shR * ((q ? b.shW : -b.shW) * (b.shW > .17f ? BROAD : 1)); }
// How one person carries himself: from his seed, sex and age.
struct Bearing {
  float swing, sway, stoop, lift;  // arms, hips, back, feet: 1 is common, stoop 0..1
  float toe, wide, lean, bent, down, odd;  // feet turned out, tracks apart, trunk forward, elbows, eyes on the ground, one arm more than the other
  explicit Bearing(const Look &L) {
    const float a = fmodf(L.seed * .37f, 1), b = fmodf(L.seed * .61f + .2f, 1);
    stoop = smooth(.5f, 1.05f, L.age);
    swing = lerp(.70f, 1.25f, a) * (1 - .40f * stoop);
    sway = lerp(.75f, 1.25f, b) * (L.fem ? 1.30f : 1.f) * (1 - .3f * stoop);
    lift = lerp(.85f, 1.15f, a) * (1 - .45f * stoop);
    const float c = fmodf(L.seed * .73f + .4f, 1), d = fmodf(L.seed * .29f + .7f, 1), heavy = sat(L.belly);
    toe = lerp(.03f, .22f, c) * (L.fem ? .7f : 1.f) + .08f * heavy;
    wide = 1 + .28f * heavy + .15f * stoop + .12f * (d - .5f);
    lean = .035f * (d - .35f) - .015f * heavy;
    bent = .030f * a * c, down = .16f * d * d, odd = .22f * (b - .5f);
    sway *= 1 + .35f * heavy;
  }
};
static float glance(float t, int seed) {  // where somebody looks: he holds it for a while, then turns quickly to something else. -1..1
  const float i = floorf(t), f = smooth(0, .16f, t - i);
  auto h = [&](float k) { return sinf(k * 12.9898f + seed * 3.77f) * cosf(k * 4.13f + seed); };
  return lerp(h(i - 1), h(i), f);
}
// Which leg carries somebody who stands: -1 left .. 1 right. He stays on one for a while, then the hips go over to the other.
static float standOn(float t, int seed) {
  const float u = t * .095f + seed * .618f, i = floorf(u), f = smooth(0, .13f, u - i);
  auto h = [&](float k) { float a = sinf(k * 12.9898f + seed * 3.77f) * 437.5f; a = (a - floorf(a)) * 2 - 1; return a > 0 ? .55f + .45f * a : -.55f + .45f * a; };
  return lerp(h(i - 1), h(i), f) + .05f * sinf(t * .7f + seed);
}
// A wrist when the phone is at the ear, from the middle of the head: the elbow hangs low in front of the ribs, the hand lies along the jaw.
static vec3 callAt(vec3 out, vec3 F) { return out * .119f + F * .083f - vec3{0, .133f, 0}; }
static vec3 callElbow(vec3 out, vec3 F) { return out * .50f + F * .30f - vec3{0, 1, 0}; }
// Eyes jump, rest a moment and jump on; they are where the head goes before it gets there.
static vec2 darting(float t, int seed) {
  const float i = floorf(t * 1.1f + .35f * sinf(t * .9f + seed) + seed * .37f);
  auto h = [&](float k) { const float a = sinf(i * k + seed * 7.13f) * 43.758f; return a - floorf(a); };
  return h(3.1f) < .45f ? vec2{0, 0} : vec2{(h(12.9898f) - .5f) * 1.3f, h(4.7f) < .18f ? -.63f : (h(7.13f)-.35f)*.37f};
}
#include "recorded.h"
static float runWeight(float v) { return smooth(1.8f, 2.5f, v); }
static float runStride(const Look &l, float v) {
  const float u = clampf(v, 2.5f, 8.f) - 2.5f, cadence = 160 + u * (7 + 1.07f * u);
  const float length = 1 + .48f * (l.scale - 1) - .025f * l.belly + .028f * (fmodf(l.seed * .47f, 1) - .5f);
  return 120 * v * length / cadence;
}
static float walkStride(const Look &l, float v) {
  const float per = 1.4f + .44f * (v - 1.4f) - .105f * smooth(.5f, 1.05f, l.age) + .082f * (fmodf(l.seed * .47f, 1) - .5f);
  return l.scale * clampf(per - .62f * (l.scale - 1), 1.06f, 1.59f);
}
static float moveStride(const Look &l, float v) {
  if (v >= 2.5f) return runStride(l, v);
  const float walk = walkStride(l, v);
  // Match the stride in runBody while the feet blend from walk to jog.
  return v <= 1.8f ? walk : lerp(walk, runStride(l, 2.5f), runWeight(v));
}
// Forward, height and pitch of the ankle. Tangents are per segment.
static vec3 ankleArc(vec3 a, vec3 b, vec3 da, vec3 db, float t) {
  return a + (b - a) * (t * t * (3 - 2 * t)) + (da * (1 - t) - db * t) * (t * (1 - t));
}
// Offset of the ankle from its flat position as the shoe rolls over heel, ball and tip.
static vec2 shoeRoll(float sn, float cs) {
  const bool tip = sn < -.151f;
  const float pivot = sn > 0 ? -.065f : tip ? .197f : .125f, height = tip ? ANKLE - .011f : ANKLE;
  return {pivot * (1 - cs) - height * sn + (tip ? .00084f : 0), height * cs - pivot * sn};
}
static BodyIn runBody(vec3 p, float yaw, const Move &m, const Look &l, const Bearing &bg) {
  BodyIn b;
  const vec3 U{0, 1, 0}, F = yawDir(yaw), R = cross(F, U);
  const float c = m.phase / TAU, phase = c - floorf(c);
  const float effort = sat((m.speed / l.scale - 2.5f) / 4.5f);
  const RunFloor *floor = m.floor;
  const float grade = floor ? floor->grade : 0;
  const float limit = floor && floor->tread ? .30f : .52f;
  const float climb = smooth(0, limit, grade), descent = smooth(0, -limit, grade);
  const float steep = climb + descent, stride = runStride(l, std::max(m.speed, 2.5f)) / l.scale;
  const float ground = lerp(.695f + .15f * effort, .431f + .028f * effort, steep), duty = ground / stride;
  const float shift = cosf(TAU * (phase - .46f * duty)), swing = cosf(m.phase + .52f), hips = cosf(m.phase + .76f);
  const float load = 2 * shift * shift - 1, lean = .100f + .12f * effort + bg.lean + .046f * bg.stoop + .18f * m.acc + .056f * m.tired + .24f * grade;
  b.up = norm(U + F * (.52f * lean) + R * (.7f * m.lean));
  b.pelvis = p + U * (.905f - (.034f + .005f * effort) * load - .26f * m.crouch - .024f * fabsf(m.acc) - .053f * steep) +
             R * (.017f * bg.sway * shift + .22f * m.lean) + F * (.009f * load + .034f * m.acc);
  b.spine = norm(U + F * (lean - .014f * load + .42f * m.crouch) + R * (.89f * m.lean - .024f * shift));
  b.hipR = norm(R + F * ((.105f + .079f * effort) * hips) + U * (.042f * shift));
  b.shR = norm(R - F * ((.165f + .085f * effort) * swing) - U * (.031f * shift));
  b.shW = l.fem ? .158f : .185f;
  b.look = norm(F - U * (.035f + .015f * load + .32f * bg.down + .08f * m.tired + .16f * descent) + R * (.3f * m.lean));
  const float stepLead = grade < 0 ? -.015f : .253f;
  const float lead = lerp(.249f - .018f * effort, stepLead, steep);
  const float pitch = .19f * (1 - effort) * (1 - steep), push = .60f + .39f * effort;
  const vec3 centre = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * SHOULDER;
  for (int q = 0; q < 2; q++) {
    const float sign = q ? 1.f : -1.f;
    const vec3 out = R * sign, dir = norm(F + out * (.55f * bg.toe));
    float t = phase + (q ? 0 : .5f);
    if (t >= 1) t -= 1;
    float pt, x, y, z = (.048f - .016f * effort) * bg.wide;
    float d, h;
    if (t <= duty) {
      // Roll over fixed points of the sole, from the heel to the upturned tip.
      const float k = t / duty, roll = sat((k - .46f) / .54f);
      pt = pitch * smooth(.21f, 0, k) - push * roll * roll * (1.55f - .55f * roll);
      d = sinf(pt), h = cosf(pt);
      const vec2 lift = shoeRoll(d, h);
      x = lead - stride * t + lift.x * dot(dir, F);
      z += lift.x * dot(dir, out);
      y = lift.y;
    } else {
      const float u = (t - duty) / (1 - duty), travel = stride - ground;
      const float lift = .35f + .254f * effort + .067f * (bg.lift - 1) - .036f * m.tired;
      const float sn = sinf(push), cs = cosf(push), offset = .197f * (1 - cs) + .071f * sn + .00084f;
      const vec3 off{lead - ground + offset * dot(dir, F), .197f * sn + .071f * cs, -push},
                 kick{-.36f + .06f * effort, lift, -1.49f - .30f * effort},
                 drive{.15f + .131f * effort, .20f + .17f * effort, -.64f + .31f * effort},
                 land{lead - pitch * (ANKLE + .032f * pitch), ANKLE + pitch * (.065f - .041f * pitch), pitch};
      const vec3 start{-.30f - .33f * effort, .54f + .46f * effort, -3.4f - 2.7f * effort},
                 rise{.93f + .16f * effort, 0, .32f}, drop{1.19f, -.39f - .39f * effort, 2.8f};
      vec3 a;
      if (u < .32f)
        a = ankleArc(off, kick, start * .32f, rise * .32f, u / .32f);
      else if (u < .68f)
        a = ankleArc(kick, drive, rise * .36f, drop * .36f, (u - .32f) / .36f);
      else
        a = ankleArc(drive, land, drop * .32f, vec3{-travel, -.83f - .58f * effort, 0} * .32f, (u - .68f) / .32f);
      z += .040f * (4 * u * (1 - u)) + lerp(offset, land.x - lead, u) * dot(dir, out);
      x = a.x, y = a.y, pt = a.z;
      d = sinf(pt), h = cosf(pt);
    }
    vec3 an = p + F * x + U * y + out * z;
    if (floor && floor->tread) {
      const bool leaving = t - duty < 1 - t;
      const float travel = stride * std::min(t - duty, 1 - t);
      // A changing grade at the landing must not change the chosen tread.
      const vec3 at = F * (stepLead - stride * (leaving ? t : t - 1)) + out * ((.048f - .016f * effort) * bg.wide);
      const vec3 local = an - p;
      const vec3 foot = travel <= 0 ? local + F * (stepLead - lead) : local;
      an = p + lerp(local, floor->stairs(foot, at, dir, l.scale, d, h, travel, leaving), smooth(0, .43f, fabsf(grade)));
    } else if (floor) {
      // Pitch about the point of contact, not about the ankle.
      const float tilt = dot(floor->slope, dir), inv = 1 / sqrtf(1 + tilt * tilt);
      const float pivot = d > 0 ? -.065f : d < -.151f ? .197f : .125f, height = d < -.151f ? .071f : ANKLE;
      const float along = pivot * h + height * d, down = height * h - pivot * d;
      an.y += dot(floor->slope, F * x + out * z) + tilt * along;
      an += dir * (along - (along + tilt * down) * inv) + U * ((down - tilt * along) * inv - down);
      const float sn = (d + tilt * h) * inv;
      h = (h - tilt * d) * inv, d = sn;
    }
    if (t > duty) {
      // Keep some bend as the shin swings forward under the knee.
      const vec3 leg = b.pelvis + b.hipR * (sign * .095f) - b.up * .03f - an;
      const float gap = dot(leg, leg) - .835f * .835f;
      if (gap > -.04f) an.y += .33f * (gap + sqrtf(gap * gap + .0001f));
    }
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + (dir * h + U * d) * .15f;
    (q ? b.upR : b.upL) = U * h - dir * d;
    (q ? b.kneeR : b.kneeL) = F + out * (.075f * bg.wide);

    const float a = -sign * swing, reach = 1 + .37f * (bg.swing - 1) + bg.odd * sign * .45f - .12f * m.tired;
    const float sleeve = (l.topT == 5 || l.topT == 3 ? .105f : .03f) + .14f * l.belly + .103f * l.fem + (l.skirt ? .068f : 0);
    const bool carry = q && m.carrying;
    const float upper = carry ? -.37f + .21f * a : -.27f + a * (.47f + .48f * effort) * reach;
    const float lower = carry ? 1.08f + .20f * a : upper + 1.62f + .185f * a + .10f * (1 - a * a) - .11f * m.tired;
    const vec3 arm = norm(F * sinf(upper) - U * cosf(upper) + out * (.159f + sleeve - .062f * a));
    const float room = (l.topT == 3 ? .302f : l.topT == 5 || l.topT == 2 ? .105f : .048f) * effort * sat(.62f - a);
    const vec3 fore = norm(F * sinf(lower) - U * cosf(lower) - out * (carry ? .028f : .092f + .302f * a + .055f * a * a - room));
    const vec3 sh = centre + b.shR * (sign * b.shW * (l.fem ? 1 : BROAD));
    if (q && (l.bag == 2 || l.bag == 3)) {
      b.haR = sh + out * (.129f + .045f * l.belly + (l.topT == 3 ? .039f : 0)) - U * .50f + F * (.045f + .059f * a);
      b.elbR = out * .25f - F;
    } else {
      (q ? b.haR : b.haL) = sh + arm * UARM + fore * FARM;
      (q ? b.elbR : b.elbL) = arm - fore;
      (q ? b.pmR : b.pmL) = norm(projPlane(-out, fore)) * .095f;
    }
  }
  return b;
}
static BodyIn walkBody(vec3 p, float yaw, const Move &m, const Look &l, const Bearing &bg) {
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R = cross(F, U);
  const float stride = walkStride(l, m.speed) / l.scale, pace = stride / 1.4f;
  const float turn = cosf(m.phase), shift = sinf(m.phase), arm = cosf(m.phase - .16f);
  const float swing = pace * (.7f + .3f * bg.swing), sway = .023f * (.6f + .4f * bg.sway);
  BodyIn b;
  const float cycle = m.phase / TAU;
  float phase = cycle - floorf(cycle);
  if (phase >= 1) phase = 0;
  const vec3 gaze = recordedWalk.gaze(l, phase);
  b.up = U;
  b.hipR = norm(R + F * (.09f * turn * pace) + U * (.035f * shift));
  b.shR = norm(R - F * (.073f * swing * arm) - U * (.021f * shift));
  b.spine = norm(U + F * (.033f + bg.lean + .024f * bg.stoop + .14f * m.acc + .035f * m.tired) + R * (.78f * m.lean - .015f * shift));
  b.look = norm(F - U * (.035f + .32f * bg.down - .38f * gaze.y) + R * (.42f * gaze.z + .30f * m.lean));
  b.shW = l.fem ? .158f : .185f;
  b.pelvis = p + R * (sway * shift);
  const float lead = stride * .254f, duty = .61f, heel = .32f * pace, push = .90f * pace;
  const float side = (l.fem ? .051f : .060f) * bg.wide;
  const vec3 dir0 = norm(F + R * (.68f * bg.toe));
  const float dx = dot(dir0, F), dz = dot(dir0, R);
  auto roll = [&](float t, float pt) {
    const vec2 lift = shoeRoll(sinf(pt), cosf(pt));
    return vec3{lead - stride * t + lift.x * dx, lift.y, side + lift.x * dz};
  };
  const float leg = THIGH + SHIN;
  const vec3 land = roll(0, heel);
  for (int q = 0; q < 2; q++) {
    const float sign = q ? 1.f : -1.f;
    const vec3 out = R * sign, dir = F * dx + out * dz;
    // Adding before wrapping can round both legs out of support.
    const float t = q ? phase : (phase < .5f ? phase + .5f : phase - .5f);
    float pt;
    vec3 foot;
    if (t <= duty) {
      const float toe = sat((t - .36f) * 4), back = sat(1 - t / .108f);
      pt = heel * back * back - push * toe * toe * (.30f + .70f * toe);
      foot = roll(t, pt);
      if (t < .5f) {
        // The supporting leg sets the height. Use 2(1 - cos bend) ~ bend squared.
        const float bend = .107f + (.19f + .33f * (pace - 1)) * smooth(0, .14f, t) * smooth(.305f, .14f, t);
        const vec3 at = F * foot.x + out * foot.z - b.hipR * (.095f * sign) - R * (sway * shift);
        float y = foot.y + .03f + at.y + sqrtf(leg * leg - THIGH * SHIN * bend * bend - dot(flat(at), flat(at)));
        // Transfer weight to the next heel before the trailing leg folds.
        if (t > .40f) {
          const float x = land.x - .095f * .09f * pace, z = land.z - .095f;
          const float hit = land.y + .03f + sqrtf(leg * leg - THIGH * SHIN * .107f * .107f - x * x - z * z);
          const float weight = smooth(.40f, .5f, t);
          y = lerp(y, hit - (.5f - t) * .028f, weight * weight);
        }
        b.pelvis.y = p.y + y;
      }
    } else {
      const float u = (t - duty) / (1 - duty);
      const vec3 leave = roll(duty, -push);
      const vec3 off{leave.x, leave.y, -push}, kick{-.115f * pace, .19f + .042f * (pace - 1) + .008f * (bg.lift - 1), -.562f - .135f * (pace - 1)},
                 pass{.211f * pace, .118f + .010f * (pace - 1), .04f}, hit{land.x, land.y, heel};
      const vec3 start{.22f, .42f, -5.25f * pace}, rise{1.13f * pace, -.51f, 2.95f}, drop{pace, .062f, 1.8f};
      vec3 a;
      if (u < .39f)
        a = ankleArc(off, kick, start * .39f, rise * .39f, u / .39f);
      else if (u < .69f)
        a = ankleArc(kick, pass, rise * .30f, drop * .30f, (u - .39f) / .30f);
      else
        a = ankleArc(pass, hit, drop * .31f, vec3{-stride * (1 - duty), -.18f - .55f * (pace - 1), -1.25f} * .31f, (u - .69f) / .31f);
      pt = a.z;
      foot = {a.x, a.y, lerp(leave.z, land.z, u) + .014f * 4 * u * (1 - u)};
    }
    const vec3 an = p + F * foot.x + U * foot.y + out * foot.z;
    const float sn = sinf(pt), cs = cosf(pt);
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + (dir * cs + U * sn) * .15f;
    (q ? b.upR : b.upL) = U * cs - dir * sn;
    (q ? b.kneeR : b.kneeL) = F + out * (.08f * bg.wide);
  }
  const float ease = std::max(.047f * (l.baggy - 1), l.wear & WR_BADGE ? .032f : 0.f);
  b.girth = clampf(.86f + .33f * (l.bulk - 1) + .08f * l.belly + (l.topT == 5 ? .13f : l.topT == 3 ? .08f : 0), .83f, 1.08f);
  for (int q = 0; q < 2; q++) {
    const float sign = q ? 1.f : -1.f;
    const vec3 out = R * sign;
    const bool bag = q && (l.bag == 2 || l.bag == 3);
    const float a = -sign * arm * swing * (1 + sign * bg.odd) * (bag ? .27f : 1.f);
    const float upper = -.16f + .30f * a, lower = upper + .31f + .096f * a + bg.bent;
    const float angle = .100f + ease + .068f * l.fem + .03f * l.belly + .06f * (l.bulk - 1) + (l.topT == 3 ? .095f : l.topT == 5 ? .061f : 0)
                        + (bag ? .096f : l.bag == 4 && !q ? .046f : .017f) + (l.skirt ? .037f : 0);
    const vec3 u = norm(F * sinf(upper) - U * cosf(upper) + out * angle);
    const vec3 v = norm(F * sinf(lower) - U * cosf(lower) + out * (angle - .100f - .027f * a));
    (q ? b.haR : b.haL) = shoulderAt(b, q) + u * UARM + v * FARM;
    (q ? b.elbR : b.elbL) = u - v;
  }
  return b;
}
static BodyIn blendMove(BodyIn b, const BodyIn &r, float w) {
  b.pelvis = lerp(b.pelvis, r.pelvis, w);
  b.spine = norm(lerp(b.spine, r.spine, w));
  b.up = norm(lerp(b.up, r.up, w));
  b.hipR = norm(lerp(b.hipR, r.hipR, w));
  b.shR = norm(lerp(b.shR, r.shR, w));
  b.look = norm(lerp(b.look, r.look, w));
  b.anL = lerp(b.anL, r.anL, w), b.anR = lerp(b.anR, r.anR, w);
  b.toeL = lerp(b.toeL, r.toeL, w), b.toeR = lerp(b.toeR, r.toeR, w);
  b.upL = norm(lerp(b.upL, r.upL, w)), b.upR = norm(lerp(b.upR, r.upR, w));
  b.kneeL = lerp(b.kneeL, r.kneeL, w), b.kneeR = lerp(b.kneeR, r.kneeR, w);
  b.haL = lerp(b.haL, r.haL, w), b.haR = lerp(b.haR, r.haR, w);
  b.elbL = lerp(b.elbL, r.elbL, w), b.elbR = lerp(b.elbR, r.elbR, w);
  b.pmL = lerp(b.pmL, r.pmL, w), b.pmR = lerp(b.pmR, r.pmR, w);
  b.palm[0] = lerp(b.palm[0], 1, w), b.palm[1] = lerp(b.palm[1], 1, w);
  b.girth = lerp(b.girth, r.girth, w);
  b.sunk = lerp(b.sunk, r.sunk, w);
  return b;
}
// Blend at the sole. Interpolating ankles lifts the planted foot as the heel rolls up.
static BodyIn intoRun(const BodyIn &walk, const BodyIn &run, float w, float ground) {
  BodyIn b = blendMove(walk, run, w);
  auto offset = [](vec3 toe) {
    const vec3 d = norm(toe);
    const float cs = len(flat(d));
    const vec2 roll = shoeRoll(d.y, cs);
    return flat(d) * (roll.x / std::max(.01f, cs)) + vec3{0, roll.y, 0};
  };
  for (int q : {0,1}) {
    vec3 &ankle = q ? b.anR : b.anL, &toe = q ? b.toeR : b.toeL;
    const float high = q ? std::max(walk.anR.y, run.anR.y) : std::max(walk.anL.y, run.anL.y);
    const float k = smooth(.32f, .205f, high - ground);
    if (k == 0) continue;
    const vec3 a = q ? walk.toeR - walk.anR : walk.toeL - walk.anL;
    const vec3 r = q ? run.toeR - run.anR : run.toeL - run.anL;
    const vec3 by = (offset(toe - ankle) - lerp(offset(a), offset(r), w)) * k;
    ankle += by, toe += by;
  }
  return b;
}
static BodyIn stepBody(vec3 p, float yaw, const Move &m, const Look &L, float tm) {
  BodyIn b;
  const bool back = fabsf(m.dir) > 1.95f;
  const float dir = back ? wrapPi(m.dir + PI) : m.dir;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U), D = yawDir(yaw + dir), H = yawDir(yaw + dir * .55f), HR = cross(H, U);
  b.shW = L.fem ? .158f : .185f;
  const float v = m.speed, st = smooth(.05f, .8f, v), rn = smooth(2.1f, 3.6f, v), sp = smooth(4.4f, 7.f, v), per = strideOf(v),
              cl = std::min(.62f * per, lerp(.84f, .92f, sp)), duty = cl / per, lat = lerp(L.fem ? .062f : .082f, .055f, rn), cr = m.crouch;
  float c0 = m.phase / TAU, cyc = c0 - floorf(c0);
  if (back) cyc = 1 - cyc;
  const float sw = cosf(TAU * cyc), roll = cosf(TAU * (cyc - .30f)), br = sinf(tm * 1.6f);
  float hh = lerp(lerp(.950f, .914f, st), .900f - .008f * sp, rn) -
             st * lerp(.027f * cosf(2 * TAU * (cyc - .06f)), (.034f + .008f * sp) * cosf(2 * TAU * (cyc - duty * .5f)), rn) - .26f * cr -
             .05f * std::max(0.f, -m.acc);
  b.up = norm(U + F * (.05f * rn + .05f * sp + .12f * m.acc + .10f * cr) + R_ * (m.lean * .7f));
  b.pelvis = p + U * hh + HR * (.020f * st * (1 - .5f * rn) * roll) + F * (.02f * rn + .05f * m.acc - .06f * cr) + R_ * (m.lean * .22f);
  b.hipR = norm(HR + H * (lerp(.13f, .24f, rn) * st * sw) + U * (.035f * st * roll));
  b.spine = norm(U + F * (.045f + .045f * st + .11f * rn + .10f * sp + .22f * m.acc + .42f * cr - .03f * L.belly) + R_ * (m.lean * .9f) +
                 F * (.004f * br * (1 - st)));
  b.shR = norm(R_ - F * (lerp(.16f, .34f, rn) * st * sw));
  b.look = norm(F + U * (-.06f - .05f * sp + .05f * cr) + R_ * (m.lean * .3f));
  const Bearing bg(L);
  const float rest = (1 - st) * (1 - smooth(.1f, .4f, cr));  // standing
  const float on = rest * standOn(tm, 7);
  b.pelvis += R_ * (.036f * on) - U * (.009f * bg.stoop);
  b.hipR = norm(b.hipR + U * (.070f * on));
  b.shR = norm(b.shR - U * (.036f * on + .030f * st * roll * (1 - rn)) - F * (.05f * st * (1 - rn) * sw * bg.swing));
  b.spine = norm(b.spine + F * (.13f * bg.stoop) - R_ * (.036f * on + .022f * st * (1 - rn) * roll * bg.sway));
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, x1 = lerp(cl * .5f - .055f, cl * .42f, rn), x0 = x1 - cl;
    float c = cyc + (q ? 0 : .5f), x, pt, y = 0;
    c -= floorf(c);
    if (c < duty) {
      float k = c / duty;
      x = x1 - c * per;
      pt = lerp(.30f, .12f, rn) * smooth(.16f, 0, k) - .95f * powf(sat((k - .55f) / .45f), 1.4f);
    } else {
      float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = lerp(-.28f, -.85f, rn);
      x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
      pt = lerp(-.95f, .30f, smooth(.05f, .80f, u));
      pt = lerp(pt, lerp(-1.35f, .12f, smooth(.25f, .85f, u)), rn);
      y = lerp(.045f * sinf(PI * u), lerp(.21f, .34f, sp) * sinf(PI * powf(u, .72f)), rn);
    }
    float side = lerp(.105f, lat, st);
    x = lerp(q ? -.03f : .075f, x, st);
    pt *= st;
    y *= st;
    vec3 d0 = norm(H + HR * (o * lerp(.26f, .08f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt), at;
    float pv = pt < 0 ? .13f : -.06f;
    at = p + D * x + d0 * pv + HR * (o * side) + U * y;
    vec3 an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = H + HR * (o * .10f);
  }
  for (int q = 0; q < 2; q++) {  // arms swing against the legs; elbows fold as the pace rises
    const float o = q ? 1.f : -1.f, a = q ? -sw : sw, fs = a * st, t = .5f + .5f * a;
    vec3 sh = shoulderAt(b, q), out = R_ * o;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    vec3 w = F * (.055f + (fs > 0 ? .21f : .18f) * fs * lerp(q && (L.bag == 2 || L.bag == 3) ? .35f : bg.swing, 1.f, rn) + .06f * cr) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs) - .004f * br * (1 - st)) +
             out * (.045f + fat - .03f * std::max(0.f, fs)),
         bk = lerp(F * -.06f - U * .345f + out * .075f, F * -.11f - U * .305f + out * .07f, sp),
         fw = lerp(F * .31f - U * .13f - out * .07f, F * .36f + U * .02f - out * .09f, sp), r = lerp(bk, fw, t) - U * (.07f * sinf(PI * t));
    vec3 fd = lerp(w, r, q && (L.bag == 2 || L.bag == 3) ? rn * .25f : rn);  // what he carries hangs, also when he runs
    (q ? b.haR : b.haL) = sh + fd;
    (q ? b.elbR : b.elbL) = F * lerp(-1.f, -.7f, rn) - U * lerp(.35f, .55f, rn) + out * lerp(.35f, .16f, rn);
    if (rn > .5f) (q ? b.pmR : b.pmL) = restPalm(norm(fd + F * .3f), F, b.spine, q) * .105f;
  }
  return b;
}
static BodyIn moveBody(vec3 p, float yaw, Move m, const Look &l, float tm, float weight = -1, float walk = -1) {
  const float run = (weight < 0 ? runWeight(m.speed) : weight) * smooth(1.2f, .25f, fabsf(m.dir));
  const Bearing bg(l);
  if (run >= 1) return runBody(p, yaw, m, l, bg);
  Move step = m;
  const float straight = smooth(.45f, .05f, fabsf(m.dir)) * smooth(.5f, 0, m.crouch);
  if (walk >= 0) step.speed = walk;
  const float forward = smooth(.05f, .85f, step.speed) * straight;
  BodyIn b;
  if (forward < 1) {
    Move other = m;
    other.speed *= 1 - straight;
    b = stepBody(p, yaw, other, l, tm);
  }
  if (forward > 0) {
    const BodyIn stride = walkBody(p, yaw, step, l, bg);
    b = forward >= 1 ? stride : blendMove(b, stride, forward);
  }
  return run > 0 ? intoRun(b, runBody(p, yaw, m, l, bg), run, p.y) : b;
}
static Skel sized(Skel k, vec3 p, float s) {
  if (s != 1)
    for (auto &q : k.j) q = p + (q - p) * s;
  return k;
}  // a taller or shorter person, feet on the same spot

// ---- pedestrians ----
static float cycleOf(const Look &l, float v) { return moveStride(l, v); }
// Where the wrists go when arms are folded: the right hand on the left upper arm, the left one under the right elbow. girth: how far his front stands out.
static float girthOf(const Look &L) { return (torso(.22f, L.fem).y * 1.07f + L.belly * .06f) * L.bulk + (L.topT == 5 ? .022f : .010f); }
static vec3 foldAt(int q, vec3 ch, vec3 rt, vec3 f, float girth) {
  return q ? ch - rt * .050f + f * (girth + .085f) - vec3{0, .120f, 0} : ch + rt * .054f + f * (girth + .077f) - vec3{0, .206f, 0};
}
struct WalkPose {
  BodyIn body;
  float clear = 0;
  bool loose = false;
  uint8_t hidden = 0;
};
static void jacketPockets(BodyIn &b, const Look &l, vec3 F, vec3 R) {
  const float y = l.topT == 1 ? .070f : .030f;
  const vec3 w = torso(y, l.fem) * (l.bulk * (l.topT == 5 ? 1.14f : 1.06f));
  for (int q = 0; q < 2; q++) {
    const vec3 out = q ? R : -R;
    const vec3 h = l.topT == 1 ? out * (w.x * .60f) + F * (w.y * .74f + l.belly * .05f) : out * (w.x * .84f) + F * (w.y * .46f);
    (q ? b.haR : b.haL) = b.pelvis + b.spine * y + h;
    (q ? b.elbR : b.elbL) = out - F * .8f;
    (q ? b.pmR : b.pmL) = -out * .07f;
  }
}
static WalkPose atRest(vec3 p, float yaw, float react, float cheer, bool sit, const Look &L, const Bearing &bg, int seed, bool idler, bool pock) {
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  const float sc = L.scale, tm = gTime + seed * 1.7f;
  const int kind = seed % 5;
  b.shW = L.fem ? .158f : .185f;
  const float lk = .55f * glance(tm * .31f, seed) + .05f * sinf(tm * .9f);
  const float wt = sit ? 0 : standOn(tm, seed);
  const float hh = .951f - .085f * react - .009f * bg.stoop - cheer * (.045f + .035f * sinf(tm * 8.5f));
  b.up = U;
  b.pelvis = p + U * hh + R_ * (.050f * wt * (1 - cheer) + .006f * sinf(tm * .9f)) - F * (react * .10f);
  b.hipR = norm(R_ + F * (.10f * wt) + U * (.095f * wt * (1 - react)));
  b.spine = norm(U + F * (.040f - .03f * L.belly - react * .22f + cheer * .02f + .17f * bg.stoop) - R_ * (.055f * wt * (1 - cheer)));
  b.shR = norm(R_ - F * (.06f * wt) - U * (.055f * wt * (1 - react)));
  b.look = norm(F + U * (-.06f + react * .05f + .05f * bg.stoop + .10f * glance(tm * .23f, seed + 9) * (1 - react)) + R_ * (lk * (1 - react)));
  if (sit) {
    Ground g = W.ground(p.x + F.x * .5f, p.z + F.z * .5f, p.y - .05f);
    float gy = std::max(g.y, p.y - .52f) - p.y;
    if (recordedWalk.on) gy /= sc;  // the seat height stays fixed when the skeleton is scaled
    b.pelvis = p + U * .115f - F * .02f;
    const float lean[] = {.16f, .50f, .22f, .12f, .10f};
    b.spine = norm(U + F * lean[kind] + R_ * (.03f * sinf(seed * 1.3f)));
    b.hipR = R_, b.shR = norm(R_ + F * (.05f * sinf(seed * 2.1f)));
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      const bool ahead = q == (seed >> 2 & 1);  // no two feet stand side by side
      vec3 a = p + F * ((ahead ? .46f : .38f) + (kind == 4 ? .07f : 0)) + R_ * (o * (L.skirt || L.fem ? .085f : .10f + .05f * (kind == 1))) + U * (gy + ANKLE);
      (q ? b.anR : b.anL) = a;
      (q ? b.toeR : b.toeL) = a + norm(F + R_ * (o * .25f)) * .15f;
      (q ? b.kneeR : b.kneeL) = U + F * .4f + R_ * (o * .15f);
    }
  } else {
    for (int q = 0; q < 2; q++) {
      const float sign = q ? 1.f : -1.f;
      const bool back = q == (kind & 1);
      const float side = (L.fem ? .085f : .105f) + (back ? -.015f : .015f);
      const float x = (back ? -.015f : .070f - .03f * bg.stoop) + react * (q ? -.20f : .06f);
      const vec3 d = norm(F + R_ * (sign * (back ? .16f : .36f)));
      const vec3 an = p + F * x + R_ * (sign * side) + U * ANKLE;
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + d * .15f;
      (q ? b.kneeR : b.kneeL) = F + R_ * (sign * .10f);
    }
  }
  if (recordedActions.active()) {
    // Keep the different resting poses and seat heights. Take the small
    // turns of the shoulders and head from a different time for each person.
    auto rest = recordedActions.sample(sit ? 3 : 1, L.fem, gTime + (seed % 113) * 1.71f);
    const float w = (1 - sat(react)) * (1 - cheer);
    auto axis = [&](int j) { vec3 v = rest.v[j]; return F * v.x + U * v.y + R_ * v.z; };
    b.spine = norm(lerp(b.spine, axis(RecordedWalk::BACK), .34f * w));
    b.shR = norm(lerp(b.shR, axis(RecordedWalk::SHOULDERS), .65f * w));
    b.look = norm(lerp(b.look, axis(RecordedWalk::GAZE), .55f * w));
  }
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + U * .5f) * .085f;
  // A relaxed hand can skim the hip. Give big coats and full hands their old clearance.
  if (!sit && idler && L.topT!=3 && L.topT!=5)
    b.girth=lerp(1.f,clampf(.85f+.36f*(L.bulk-1)+.05f*L.fem+.09f*L.belly,.83f,1.f),
                 (1-sat(react))*(1-cheer));
  const bool sunk = !sit && idler && (L.bag < 2 || L.bag == 4) && !L.skirt && L.topT != 3 && kind == 3 && seed % 3;  // both hands in the trousers
  const float girth = girthOf(L);
  uint8_t hid = 0;
  for (int q = 0; q < 2; q++) {
    float o = q ? 1.f : -1.f;
    const bool load = q && (L.bag == 2 || L.bag == 3);
    vec3 sh = ch + b.shR * (o * b.shW), out = R_ * o, h, pm{}, el = -F - U * .35f + out * .35f;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    if (L.bag == 4 && !q) fat += .036f;
    h = sh + F * .060f - U * (.525f - bg.bent - .003f * sinf(tm * 1.5f)) + out * (.009f + fat);
    if (sit) {
      const bool ahead = q == (seed >> 1 & 1);
      h = b.pelvis + F * (ahead ? .36f : .27f) + out * (ahead ? .12f : .10f) + U * .10f;
      el = -F * .3f - U + out * .5f;
      pm = -U * .07f;
      if (kind == 0 && !load) {  // one hand in the other, in the lap
        h = b.pelvis + F * (.245f + .06f * L.belly + .032f * q) + out * .040f + U * (.068f + .012f * q);
        pm = -U * .035f - out * .055f;
        el = -F * .5f - U * .6f + out;
      } else if (kind == 1 && !load) {  // elbows on the knees
        h = b.pelvis + F * (.50f + .02f * q) + out * .035f + U * .07f;
        pm = -out * .06f - U * .03f;
        el = out - U * .8f;
      } else if (kind == 4 && !ahead && !load) {  // a hand beside him on the bench
        h = b.pelvis + F * .05f + out * .265f + U * .005f;
        el = out * .4f - F;
      }
    }
    if (!pock && !sit && idler && (L.bag < 2 || L.bag == 4)) {
      const vec3 low = b.pelvis;
      if (bg.stoop > .3f && kind == 1) {  // hands behind the back
        h = low - F * .165f + out * .035f + U * .01f;
        el = out - F * .4f;
        pm = -F * .07f;
      } else if (kind == 2 && seed % 3) {  // arms folded
        h = foldAt(q, ch, R_, F, girth);
        el = -U + out * 1.2f - F * .2f;
        pm = q ? -F * .068f - U * .015f : -F * .065f - U * .02f;
        if (!q && L.topT) hid |= 1;  // under the other arm in thick sleeves
      } else if (L.bag == 1 && kind == 3 && (q || seed & 4)) {  // a thumb behind the strap of the bag
        h = ch + out * .118f + F * (girth + .030f) - U * .045f;
        el = -U + out * .45f - F * .2f;
        pm = -out * .045f - F * .055f;
      } else if (sunk || (kind == 4 && q == (seed >> 1 & 1) && seed % 4)) {
        const vec3 w = torso(-.05f, L.fem) * (L.bulk * 1.03f);
        h = low + out * (w.x * .86f) + F * (w.y * .42f) - U * .050f;
        el = out * .7f - F;
        pm = -out * .07f;
        hid |= 1 << q;
      } else if (kind == 4 && seed % 4 == 0) {  // hands on hips
        h = low + out * .19f + U * .07f + F * .04f;
        el = out - F * .5f;
        pm = -out * .07f;
      } else if (kind == 3 && L.topT != 5 && L.bulk < 1.12f) {  // one hand holds the other
        h = low + F * (.150f * L.bulk + .035f * L.belly + .03f + .022f * q + (L.topT ? .03f : 0)) + out * .025f - U * (q ? .035f : .060f);
        el = out * .7f - F * .5f - U * .3f;
        pm = -F * .07f;
      }
    }
    if (load) h = sh + out * (.075f + fat) - U * .535f + F * .03f;
    (q ? b.haR : b.haL) = h;
    (q ? b.elbR : b.elbL) = el;
    (q ? b.pmR : b.pmL) = pm;
  }
  const bool folded = !sit && idler && (L.bag < 2 || L.bag == 4) && kind == 2 && seed % 3 && !pock, loose = !sit && (sunk || kind == 4 || folded);
  if (pock) jacketPockets(b, L, F, R_);
  b.sunk = (pock || loose) ? (1 - sat(react)) * (1 - cheer) : 0;
  return {b, folded ? 0.f : 1.f, pock || loose, uint8_t(pock ? 3 : hid)};
}
static WalkPose walkPose(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &l, const Bearing &bg, int seed, bool armed, bool studio) {
  const bool idler = !l.hold && !armed;
  const bool pocket = !studio && !l.bag && idler && (l.topT == 1 || l.topT == 5 || (l.topT == 2 && seed % 3 == 0)) && seed % 5 < 3;
  const float weight = sit ? 0 : smooth(.05f, .7f, speed);
  WalkPose pose;
  if (weight < 1) pose = atRest(p, yaw, react, cheer, sit, l, bg, seed, idler, pocket);
  if (weight <= 0) return pose;
  BodyIn b = walkBody(p, yaw, Move{phase, speed}, l, bg);
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R = cross(F, U);
  const float tm = gTime + seed * 1.7f;
  b.look = norm(b.look + R * ((.25f * glance(tm * .31f, seed) + .022f * sinf(tm * .9f)) * (1 - react)));
  const vec3 by = F * (-.10f * react) - U * (.085f * react + cheer * (.045f + .035f * sinf(tm * 8.5f)));
  b.pelvis += by, b.haL += by, b.haR += by;
  if (pocket) {
    jacketPockets(b, l, F, R);
    b.sunk = (1 - sat(react)) * (1 - cheer);
  }
  if (weight >= 1) return {b, 0, pocket, uint8_t(pocket ? 3 : 0)};
  pose.body = blendMove(pose.body, b, weight);
  pose.clear *= smooth(.15f, 1, 1 - weight);
  if (!pocket && weight > .1f) pose.hidden = 0;
  return pose;
}
// Pose from a walk phase. react throws the hands up (0..1), cheer celebrates, sit folds the legs.
static Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed, bool armed = false, float panic = 0, bool studio = false, const RunFloor *floor = nullptr) {  // armed: something in the right hand, so no pose for idle hands
  const Bearing bg(L);
  const float run = sit ? 0 : runWeight(speed);
  cheer = sat(cheer * 1.8f);
  WalkPose pose;
  if (run < 1) pose = walkPose(p, yaw, phase, speed, react, cheer, sit, L, bg, seed, armed, studio);
  BodyIn &b = pose.body;
  if (run > 0) {
    Move m{phase, speed};
    m.floor = floor;
    m.carrying = armed;
    const BodyIn r = runBody(p, yaw, m, L, bg);
    b = run >= 1 ? r : intoRun(b, r, run, p.y);
    if (run > .1f) pose.hidden = 0;
  }
  if (!L.hold && react <= .02f && cheer <= .02f && panic <= 0 && pose.clear == 0 && !pose.hidden)
    return sized(solveBody(b), p, L.scale);
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  const float st = sit ? 0 : smooth(.05f, .7f, speed), tm = gTime + seed * 1.7f;
  const float sw = cosf(TAU * (phase / TAU - floorf(phase / TAU))), beat = sinf(tm * 8.5f);
  const vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + U * .5f) * .085f, hd = b.pelvis + b.spine * .36f + U * .305f + F * .03f;
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f;
    const bool load = q && (L.bag == 2 || L.bag == 3);
    const vec3 sh = ch + b.shR * (o * b.shW), out = R_ * o;
    vec3 &h = q ? b.haR : b.haL, &el = q ? b.elbR : b.elbL, &pm = q ? b.pmR : b.pmL;
    if (L.hold == 1 && !q) {
      h = hd + callAt(out, F);
      pm = -out * .07f;
      el = callElbow(out, F);
    }
    if (L.hold == 2 && !q) {
      h = ch - R_ * .13f + F * (.22f + .01f * sw * st) - U * .166f;
      pm = R_ * .07f;
      el = -U - R_ * .3f - F * .3f;
    }
    if (react > .02f) {
      float k = smooth(0, .8f, react) * (load ? .25f : 1);
      h = lerp(h, sh + F * .33f + U * (.06f + .05f * o) + out * .06f, k);
      if (k > .5f) pm = norm(F + U * .25f) * .07f;
      el = lerp(el, -U + out * .8f, k);
    }
    if (cheer > .02f) {
      vec3 t;
      int v = seed % 3;
      if (v == 0) {
        t = sh + U * (.44f + .05f * beat) + out * (.16f + .04f * beat) + F * .10f;
        if (cheer > .5f) pm = F * .07f;
      } else if (v == 1) {
        t = ch + F * .33f - U * .03f + out * (.035f + .10f * sat(sinf(tm * 21) * .8f + .4f));
        if (cheer > .5f) pm = -out * .07f;
      } else if (q) {
        t = sh + U * (.42f + .08f * beat) + F * .14f + out * .05f;
        if (cheer > .5f) pm = -out * .12f;
      } else
        t = lerp(h, sh + F * .20f - U * .30f, .6f);
      if (load) {
        t = h;
        pm = {};
      }
      h = lerp(h, t, cheer);
      el = lerp(el, F * .25f + out - U * .4f, cheer);
    }
    if (panic > 0 && !load && !(q ? armed : L.hold)) {
      // Guard the face with one hand and keep driving the other arm.
      const float brace = panic * (q == (seed & 1) ? .73f : .24f);
      h = lerp(h, shoulderAt(b, q) + F * .22f + U * (.19f - .062f * o * sw) + out * .044f, brace);
      el = lerp(el, out - U * .65f, brace);
      pose.hidden &= ~(1 << q);
    }
  }
  Skel k = sized(solveBody(b), p, L.scale);
  if (react < .02f && cheer < .02f) k.hid = pose.hidden;
  if (pose.clear > 0) {
    Skel c = k;
    clearArms(c, L, pose.loose);
    for (int q : {J_ELL, J_HAL, J_ELR, J_HAR, J_PML, J_PMR}) k.j[q] = lerp(k.j[q], c.j[q], pose.clear);
  }
  return k;
}
// Wardrobe: a character type first, then colours and extras that suit it.
enum Role { RL_ANY, RL_COP, RL_WORKER, RL_TOURIST, RL_COOK, RL_NURSE, RL_DOORMAN, RL_COURIER, RL_CLERK, RL_N };
static Look citizenLook(Rng &r);
// Someone dressed for a job. Police wear a uniform of our own: dark blue, peaked cap, brass shield, blue and gold shoulder patch.
// Gives somebody a face that suits skin and hair, without touching the numbers the rest of him comes from.
static void someFace(Look &l) {
  uint32_t h = 2166136261u;
  for (float f : {l.skin.x, l.hair.x, l.hair.z, l.scale * .5f, l.bulk * .5f, l.pants.y, l.top.x}) h = (h ^ (uint32_t)(sat(f) * 255 + .5f)) * 16777619u;
  Rng r(h ^ h >> 15);
  const float hv = std::max(l.hair.x, l.hair.y);
  const bool grey = hv > .25f && l.hair.z > hv * .82f, fair = l.skin.y > .56f;
  l.seed = r.i(100);
  l.face = r.chance(l.skin.y < .42f ? .5f : .1f) ? 6 + r.i(2) : r.i(6);
  l.age = grey ? .7f + .3f * r.i(2) : r.f() * r.f() * .8f;
  l.eyes = !fair || (hv < .25f && !r.chance(.3f)) ? 0 : 1 + r.i(3);
  l.makeup = l.fem ? r.i(4) : 0;
  l.freckles = fair && hv > .3f && !grey && r.chance(.3f);
  if (l.hairT == 0 && !l.fem) l.hairT = std::vector<int>{0, 0, 0, 11, 11, 12, 12, 13}[r.i(8)];
  if (l.hairT == 1 && !l.hatT && r.chance(.5f)) l.hairT = 14;
  if (l.glasses) l.glasses = 1 + r.i(5);
}
static vec3 worn(vec3 c, float pure);
static Look roleLook(int role, Rng &r) {
  Look l = citizenLook(r);
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  const bool man = !l.fem;
  if (role == RL_ANY) return l;
  l.bag = l.hold = l.hatT = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = false;
  l.longS = true;
  l.sole = rgb(0x141210);
  if (man && l.hairT == 2) l.hairT = 0;
  const int hair = man ? (l.hairT == 6 ? 0 : l.hairT) : 9;
  switch (role) {
    case RL_COP:
      l.topT = 2;
      l.top = rgb(0x18213a);
      l.pants = rgb(0x141a2c);
      l.baggy = 1.14f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = rgb(0x18213a);
      l.wear = WR_BELT | WR_BADGE | WR_PATCH;
      l.beard = l.beard == 2 ? 0 : l.beard;
      l.hairT = hair;
      l.glasses = r.chance(.25f) ? 1 + 3 * (l.seed & 1) : 0;
      l.belly = man && r.chance(.3f) ? r.r(.3f, .8f) : 0;
      break;
    case RL_WORKER:
      l.topT = r.chance(.5f) ? 0 : 1;
      l.top = pk({0x6a6f78, 0x4a5d80, 0x7a6a4a, 0x35533a});
      l.top2 = l.top * .8f;
      l.pants = pk({0x3b4d6e, 0x7a5f3a, 0x4a4434});
      l.baggy = 1.35f;
      l.shoeT = 2;
      l.shoe = rgb(0xa8743a);
      l.hatT = 7;
      l.hat = pk({0xd8a818, 0xd8d8d2, 0xc8641c, 0x2f62a8});
      l.wear = WR_VEST;
      l.hairT = hair;
      break;
    case RL_TOURIST:
      l.topT = r.chance(.3f) ? 6 : 0;
      l.longS = false;
      l.top = pk({0xc2703a, 0x3f8aa8, 0xb84a52, 0x5a9a5e, 0xc2a83a, 0x8a5aa0, 0xb8b4a8});
      l.pants = pk({0xa8946a, 0x8a8468, 0x5a6d8e});
      l.baggy = 1.25f;
      l.wear = WR_CAMERA | (r.chance(.6f) ? WR_POUCH : 0) | (r.chance(.6f) && l.topT == 0 ? WR_SHORTS : 0);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.sole = rgb(0xd0ccc0);
      l.hatT = r.chance(.4f) ? 3 : r.chance(.5f) ? 2 : 0;
      l.hat = pk({0xb8ac8a, 0xb84a52, 0x3f6a9a});
      l.bag = r.chance(.4f) ? 1 : 0;
      l.glasses = r.chance(.4f) ? 1 + l.seed % 5 : 0;
      if (man) {
        l.belly = r.r(.2f, .9f);
        l.bulk = r.r(1, 1.15f);
      }
      break;
    case RL_COOK:
      l.topT = 2;
      l.top = rgb(0xb8b4aa);
      l.pants = pk({0x3a3d46, 0x26282e});
      l.trim = pk({0xd2cec4, 0x2a2d35, 0x5a1c20});
      l.baggy = 1.25f;
      l.shoeT = 1;
      l.shoe = rgb(0x17171a);
      l.hatT = r.chance(.6f) ? 8 : 0;
      l.hat = rgb(0xc0bcb2);
      l.wear = WR_APRON;
      l.hairT = hair;
      break;
    case RL_NURSE:
      l.topT = 0;
      l.longS = r.chance(.4f);
      l.top = pk({0x488088, 0x4c75a4, 0x536184, 0x426d69});
      l.top2 = rgb(0xb0aca2);
      l.pants = l.top;
      l.baggy = 1.22f;
      l.shoeT = 0;
      l.shoe = rgb(0xc8c4ba);
      l.sole = rgb(0xc0bcb2);
      l.wear = WR_BADGE;
      l.hairT = hair;
      break;
    case RL_DOORMAN:
      l.topT = 3;
      l.top = pk({0x5a1a20, 0x1c2a4a, 0x23402f});
      l.pants = rgb(0x17181c);
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = l.top;
      l.wear = WR_BRASS;
      l.hairT = hair;
      break;
    case RL_COURIER:
      l.topT = r.chance(.5f) ? 2 : 0;
      l.top = pk({0x2f6a4a, 0x8a3a1c, 0x3a4a7a});
      l.top2 = l.top;
      l.pants = l.topT ? l.top * .7f : rgb(0x26282e);
      l.baggy = 1.2f;
      l.shoe = rgb(0x26262a);
      l.hatT = 2;
      l.hat = l.top;
      l.bag = 4;
      l.bagC = pk({0x5a4538, 0x24262c, 0x5b302f});
      l.wear = l.topT ? 0 : WR_SHORTS;
      break;
    default:
      l.topT = 0;
      l.longS = true;
      l.top = pk({0xb0aca2, 0x8aa0b8, 0xb09a9a, 0x9a9ab0});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x343841, 0x4a4434});
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0x2f5a44, 0x6a4a1c});
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x1a1614);
      l.wear = WR_TIE;
      l.hold = r.chance(.3f) ? 1 + r.i(2) : 0;
      l.bag = r.chance(.3f) ? 3 : 0;
      l.bagC = rgb(0x2a1a12);
      l.hairT = hair;
      break;
  }
  if (role==RL_WORKER || role==RL_NURSE || role==RL_COURIER || role==RL_TOURIST || role==RL_COOK) {
    for (vec3 *d : {&l.top,&l.top2,&l.pants,&l.hat,&l.bagC,&l.shoe}) *d=worn(*d,role==RL_WORKER ? .54f : .46f);
    if (role==RL_COOK) l.trim=worn(l.trim,.48f);
  }
  if (role==RL_DOORMAN) l.hat=l.top=worn(l.top,.63f);
  if (role==RL_CLERK) l.trim=worn(l.trim,.54f);
  return l;
}
// Draws lots of its own out of what somebody already is, so that nobody else's numbers change.
static Rng ownDice(const Look &l, uint32_t h) {
  for (float v : {l.scale, l.bulk, (float)l.seed, (float)l.face, l.age}) h = (h ^ (uint32_t)(int)lroundf(v * 4000)) * 16777619u;
  return Rng(h ^ h >> 15);
}
// Where a family is from, roughly as the census of 2021 counts it for London, and a figure: slim, common, or heavy, which is one in four.
static void townsman(Look &l) {
  Rng r = ownDice(l, 2166136261u);
  const auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  const float k = r.f();
  const bool bare = l.trim.x == l.skin.x && l.trim.y == l.skin.y, grey = l.hair.x > .16f && l.hair.z > l.hair.x * .75f, afro = l.hairT == 2 || l.hairT == 7;
  bool dark = false;
  if (k < .70f) l.skin = pk({0xd9b29e, 0xd2a68e, 0xcda08a, 0xd6ad98, 0xc4987c, 0xddb9a6}), l.hair = pk({0x2c1f16, 0x35271c, 0x42301f, 0x1e1510, 0x4e3a2a, 0x66523c, 0x7e6a50, 0x35271c, 0x4c2e20});
  else if (k < .80f) l.skin = pk({0xa67854, 0x8f6343, 0x7a5038, 0xb08460}), l.hair = pk({0x14100e, 0x1c1411});
  else if (k < .86f) l.skin = pk({0x7a5038, 0x583a2a, 0x432c20, 0x6a4632}), l.hair = pk({0x14100e, 0x1c1411}), dark = true;
  else if (k < .92f) l.skin = pk({0xc4987c, 0xb98c6e, 0xb48664}), l.hair = pk({0x14100e, 0x1e1510, 0x2c1c12});
  else l.skin = pk({0xd2ab88, 0xc9a07c, 0xb98c6e, 0xa67854}), l.hair = pk({0x14100e, 0x17120f});
  {  // sunlight makes brown skin orange when its colour is this strong
    const float hi = l.skin.x, lo = l.skin.z, w = .30f * smooth(.24f, .40f, (hi - lo) / hi), g = .30f * l.skin.x + .59f * l.skin.y + .11f * l.skin.z;
    l.skin = lerp(l.skin, vec3{g * 1.05f, g * .985f, g * .96f}, w);
  }
  const float old = r.f(), cut = r.f();
  if (grey || old < .19f) {  // from salt and pepper to white
    l.hair = pk({0x5e5a55, 0x6a6660, 0x77736c, 0x8a867f, 0x9a968e, 0xb4b0a8});
    if (!l.fem && cut < .35f && l.hairT != 3) l.hairT = 8;
  }
  if (afro && !dark) l.hairT = l.fem ? 1 : 0;
  const bool job = l.wear & (WR_BELT | WR_BRASS | WR_VEST | WR_APRON | WR_BADGE);
  if (l.fem && !(dark && afro)) {
    static const int F[] = {1, 1, 14, 14, 14, 5, 5, 4, 4, 9, 12, 13}, J[] = {4, 9, 5, 4};  // hands full: it is tied back
    l.hairT = job ? J[(int)(cut * 3.99f)] : F[(int)(cut * 11.99f)];
  } else if (!l.fem && !job && !grey && cut > .93f)
    l.hairT = cut > .97f ? 4 : 14;
  if (!l.fem && dark && !afro) l.hairT = r.chance(.4f) ? 3 : l.hairT;
  if (bare) l.trim = l.skin;
  const float veil = r.f(), dye = r.f();
  if (l.hatT < 6 && (l.fem ? veil < (k >= .86f && k < .92f ? .50f : k >= .70f && k < .86f ? .16f : 0) : k >= .70f && k < .80f && veil < .30f)) {
    static const unsigned S[] = {0x1c1d21, 0x1c1d21, 0x1f2a40, 0x4a4d55, 0x8a7a68, 0xa89c8c, 0x7a5a5c, 0x4c5648, 0xb8b2a6, 0x3a3d44}, D[] = {0x1c1d21, 0x1c1d21, 0x1f2a40, 0x24407a, 0x5a1c26, 0xb06a24, 0xc8c4ba, 0x4a4d55, 0x3f4638, 0x1f2a40};
    l.hatT = l.fem ? 9 : 10, l.hat = rgb((l.fem ? S : D)[(int)(dye * 9.99f)]);
    l.phones = l.capBack = false, l.hairT = l.fem ? l.hairT : 3;
    if (!l.fem) l.beard = 2;
  }
  const float w = r.f();
  if (w < .24f) l.belly = l.fem ? r.r(.25f, .6f) : r.r(.5f, 1.05f), l.bulk = r.r(1.10f, 1.24f) * (l.fem ? .97f : 1);
  else if (w < .55f) l.belly = l.fem ? 0 : r.r(0, .3f), l.bulk = r.r(.98f, 1.08f);
  else l.belly = 0, l.bulk = r.r(.86f, .98f);
  l.scale = clampf((l.fem ? .935f : 1.f) + (r.f() + r.f() + r.f() - 1.5f) * .085f, l.fem ? .87f : .92f, 1.07f);
}
// A face of the street, once hair and skin are settled.
static void townFace(Look &l) {
  someFace(l);
  Rng r = ownDice(l, 84696351u);
  const bool full = l.skin.y < .30f || (l.skin.y < .42f && l.hair.x < .12f && r.chance(.25f));
  l.face = full && r.chance(.8f) ? HEADS - 8 + r.i(8) : FACES + r.i(HEADS - FACES - 8);
  l.town = 1 + r.i(255);
  if (l.age < .7f) l.age = r.f() * .69f;
  static const int M[] = {0, 0, 0, 0, 1, 1, 1, 2, 2, 3};
  if (l.fem) l.makeup = M[r.i(10)];
}
// How it is made: buttons or none, checks or plain, jeans or chinos. The same for the same person all year.
static void tailored(Look &l) {
  Rng r = ownDice(l, 1469598103u);
  const float a = r.f(), b = r.f(), c = r.f();
  const bool job = l.wear & (WR_BELT | WR_BRASS | WR_VEST | WR_APRON | WR_BADGE);
  l.pat = 0, l.shirt = false, l.legT = 0;
  if (l.hatT == 9) {  // she covers arms and legs as well
    if (l.topT == 0 && !l.longS) l.longS = true, l.top2 = l.top;
    l.wear &= ~WR_SHORTS, l.skirt = false;
  }
  if (l.topT == 0) {
    if (l.wear & WR_TIE && l.fem && c > .05f) l.wear &= ~WR_TIE, l.shirt = true, l.pat = a < .6f ? 0 : 3;  // a blouse: hardly any woman wears a tie
    else if (l.wear & WR_TIE) l.shirt = true, l.pat = a < .60f ? 0 : a < .78f ? 2 : 3;
    else if (job) {
    } else if (l.fem) l.shirt = a < .24f, l.pat = l.shirt ? (b < .55f ? 0 : b < .75f ? 3 : 2) : a < .36f ? 4 : a < .42f ? 10 : a < .54f ? 7 : l.longS && a < .82f ? 8 : 0;
    else l.shirt = a < .32f, l.pat = l.shirt ? (b < .24f ? 0 : b < .46f ? 5 : b < .56f ? 1 : b < .80f ? 2 : 3) : a < .44f ? 6 : a < .62f ? 7 : a < .68f ? 4 : a < .74f ? 9 : a < .82f ? 10 : l.longS && a < .94f ? 8 : 0;
    if (l.shirt && l.longS) l.top2 = l.top;
  } else if (l.topT == 1)
    l.pat = (a < .35f) | (b < .30f) << 1;
  else if (l.topT == 2 && !job)
    l.pat = l.top.z > l.top.x * 1.25f && l.top.z > .28f && a < .6f ? 1 : l.top.x < .32f && a > .86f ? 2 : a < .34f ? 3 : a < .46f ? 4 : 0;
  else if (l.topT == 3)
    l.pat = a < .28f;
  else if (l.topT == 4)
    l.pat = a < .18f ? 3 : 0;
  if (l.wear & WR_TIE) l.wear &= ~WR_SHORTS;
  if (!l.skirt && !job && l.topT != 4 && !l.stripes && !(l.wear & (WR_TIE | WR_SHORTS)))
    l.legT = l.pants.z > l.pants.x * 1.2f && l.pants.z > .18f ? 1 : l.pants.x < .20f && c < .45f ? 1 : c > .90f ? 3 : c > .78f && !l.fem ? 4 : 0;
}
// Anybody in the street: mostly private people, now and then somebody at work.
static vec3 worn(vec3 c, float pure) {
  const float L = dot(c, vec3{.21f, .72f, .07f});
  return lerp(vec3{1.02f, 1, .95f} * L, c, pure) * (L > .30f ? .30f / L + (1 - .30f / L) * .6f : 1.f);
}  // dye that has seen the wash: a street full of people stays quieter than the player and the signs
static Look randomLook(Rng &r) {
  float k = r.f();  // drawn first, so the order of everybody's numbers is the old one
  Look l = k > .30f ? citizenLook(r)
                    : roleLook(k < .11f    ? RL_TOURIST
                               : k < .17f  ? RL_CLERK
                               : k < .21f  ? RL_WORKER
                               : k < .24f  ? RL_COURIER
                               : k < .27f  ? RL_NURSE
                               : k < .285f ? RL_COOK
                                           : RL_DOORMAN,
                               r);
  townsman(l), townFace(l);
  // most people wear quiet things; one in eight has something loud
  static const unsigned plain[] = {0x23262e, 0x3a3d44, 0x74777c, 0x2a3348, 0xa8a59c, 0x5c5546, 0x3f4638, 0x4c2a2e, 0x8f8778, 0x1c1d21, 0x566274, 0xb9b6ae};
  const bool loud = l.seed % 8 == 0;
  if (!loud && k > .30f && l.topT != 4 && l.topT != 6 && l.seed % 5 < 3) l.top = rgb(plain[l.seed * 7 % 12]), l.hat = l.hatT == 5 ? l.top : l.hat;
  l.baggy = 1 + (l.baggy - 1) * (l.seed % 6 ? .22f : .6f);  // one in six likes them wide
  static const unsigned feet[] = {0xc8c4ba, 0x2a2b30, 0x6a6c70, 0x33415c, 0x1c1c20, 0x8c8478, 0xb4b0a6, 0x5a3a34};
  if (l.shoeT == 0) l.shoe = rgb(feet[l.seed / 3 % 8]);
  if (l.shoeT == 2 && l.seed % 3) l.shoe = rgb(l.seed % 3 == 1 ? 0x4a3020 : 0x1c1a1a);
  if (l.shoeT == 1 && l.fem && l.seed % 4) l.shoe = rgb(0x1a1718);
  for (vec3 *c : {&l.top, &l.top2, &l.pants, &l.hat, &l.bagC, &l.shoe}) *c = worn(*c, loud ? .66f : .42f);
  if (!l.skirt || l.trim.x != l.skin.x) l.trim = worn(l.trim, loud ? .66f : .42f);  // else: bare legs
  tailored(l);
  return l;
}
static Look citizenLook(Rng &r) {
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  Look l;
  int sk = r.i(9);
  static const unsigned skin[] = {0xd2a68e, 0xc4987c, 0xa67854, 0x7a5038, 0x583a2a, 0xd9b29e, 0x432c20, 0xcda08a, 0xb98c6e};
  l.skin = rgb(skin[sk]);
  bool dark = sk == 3 || sk == 4 || sk == 6;
  l.hair = dark ? pk({0x14100e, 0x1c1411}) : pk({0x1a1210, 0x2c1c12, 0x4a2f1a, 0x8a5f2c, 0x5c2a18});
  l.hat = pk({0x1f3f7d, 0xa82626, 0x202024, 0xc09a34, 0x35533a, 0x5a5e66});
  l.trim = rgb(0xd8d4c8);
  l.shoe = pk({0xd8d4ca, 0x26262a, 0x8a8c90});
  l.bagC = pk({0x24262c, 0x1f3a5c, 0x7a2420, 0x4a4a34});
  l.scale = r.r(.95f, 1.05f);
  l.bulk = r.r(.94f, 1.10f);
  l.hairT = dark ? (r.chance(.25f) ? 2 : r.chance(.3f) ? 7 : r.chance(.4f) ? 3 : 0) : (r.chance(.25f) ? 6 : 0);
  l.beard = r.chance(.2f) ? 1 : r.chance(.15f) ? 2 : r.chance(.35f) ? 3 : 0;
  const vec3 denim = pk({0x3b4d6e, 0x2a3650, 0x47597a, 0x5a6d8e});
  switch (r.i(10)) {
    case 0:
      l.topT = 5;
      l.top = pk({0xb0281f, 0x1b1c22, 0xc07a1c, 0x24407a, 0x8d9096, 0x2f5a44});
      l.pants = denim;
      l.baggy = r.r(1.45f, 1.6f);
      l.shoeT = 2;
      l.shoe = rgb(0xb07a3c);
      l.sole = rgb(0x6a4a2c);
      l.hatT = r.chance(.6f) ? 1 : r.chance(.5f) ? 2 : 0;
      l.bulk += .04f;
      break;  // puffer, denim, boots
    case 1:
      l.topT = 6;
      l.top = pk({0x16376e, 0x7c1a24, 0x1a1a1e, 0x1f5c3c, 0x6a6f78});
      l.pants = r.chance(.7f) ? l.top : rgb(0x1a1a1e);
      l.stripes = true;
      l.baggy = 1.3f;
      l.shoe = rgb(0xe2ded4);
      l.phones = r.chance(.4f);
      l.hatT = l.phones ? 0 : r.chance(.5f) ? 2 : 3;
      break;  // tracksuit
    case 2:
    case 3:
      l.topT = r.chance(.65f) ? 4 : 3;
      l.top = l.topT == 4 ? pk({0x23262f, 0x343841, 0x3b332c, 0x1f2a40}) : pk({0x8a6f4c, 0x26282e, 0x4a4f5a});
      l.pants = l.topT == 4 ? l.top : rgb(0x24262c);
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0xb08a2c, 0x2f5a44});
      l.baggy = 1.12f;
      l.shoeT = 1;
      l.shoe = pk({0x1a1614, 0x3a2416});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 3 : 0;
      l.bagC = pk({0x2a1a12, 0x15151a, 0x5a3a20});
      l.hatT = r.chance(.25f) ? 4 : 0;
      l.hat = l.top * .9f;
      l.hairT = r.chance(.4f) ? 8 : dark ? 3 : 0;
      if (r.chance(.5f)) {
        l.hair = pk({0x77736c, 0x9a968e, 0x4a4643});
        l.belly = r.r(.3f, .9f);
      }
      l.glasses = r.chance(.35f);
      l.hold = l.bag == 3 || r.chance(.4f) ? 0 : 1;
      if (l.bag == 3 && r.chance(.35f)) l.hold = 1;
      break;  // business
    case 4:
      l.topT = 1;
      l.top = pk({0x6a6f78, 0x22242a, 0x7a2424, 0x27405e, 0x3d5a3f, 0xa8752c});
      l.pants = r.chance(.5f) ? denim : pk({0x7a6a4a, 0x3a3d33, 0x26282e});
      l.baggy = 1.5f;
      l.bag = r.chance(.6f) ? 1 : 0;
      l.phones = r.chance(.35f);
      l.hatT = l.phones ? 0 : r.chance(.35f) ? 5 : r.chance(.4f) ? 2 : 0;
      if (l.hatT == 5) l.hat = l.top;
      l.capBack = r.chance(.4f);
      break;  // hoodie
    case 5:
      l.topT = 2;
      l.open = true;
      l.top = pk({0x4a5d80, 0x6a4526, 0x1c1c20, 0x6b2a22, 0x4d5636});
      l.top2 = pk({0xb8b2a4, 0x9c9a94, 0x8a2a26, 0x30333c});
      l.pants = r.chance(.6f) ? pk({0x2a3650, 0x26282e}) : pk({0x7a6a4a, 0x3a3d33});
      l.baggy = r.r(1.15f, 1.45f);
      l.hatT = r.chance(.3f) ? 2 : 0;
      l.hold = r.chance(.35f) ? 2 : 0;
      break;  // open jacket
    case 6:
      l.longS = r.chance(.4f);
      l.top = pk({0x8c2a2a, 0x2c4a78, 0x3a6a4c, 0xb07a24, 0x6a6f78, 0x5a3a6a});
      l.top2 = pk({0xa8a496, 0x26282e});
      l.pants = r.chance(.6f) ? denim : rgb(0x7a6a4a);
      l.baggy = r.r(1.35f, 1.6f);
      l.hatT = r.chance(.5f) ? 2 + r.i(2) : 0;
      l.capBack = r.chance(.5f);
      l.phones = !l.hatT && r.chance(.3f);
      break;  // tee and baggy jeans
    case 7:
      l.topT = 3;
      l.fem = true;
      l.top = pk({0x7c2028, 0x2a2c34, 0x9a7c54, 0x51604a, 0x5b3a55});
      l.pants = pk({0x26282e, 0x2a3650});
      l.baggy = 1.1f;
      l.shoeT = 2;
      l.shoe = pk({0x2a1a12, 0x17171a});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.5f) ? 2 : 4;
      l.bagC = l.bag == 2 ? pk({0xb08a5a, 0xc8c2b2, 0xa83a4c}) : pk({0x5a2a1a, 0x17171a, 0x8a5a2c});
      break;  // woman in a long coat
    case 8:
      l.fem = true;
      l.skirt = true;
      l.topT = r.chance(.5f) ? 2 : 0;
      l.longS = true;
      l.top = pk({0x9c3040, 0x2f5a78, 0xa8926a, 0x3a3d46, 0x6b4a72});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x5a2a30, 0x34507a, 0x6b5a3a});
      l.trim = r.chance(.5f) ? l.skin : pk({0x1c1a1e, 0x3a2c2c});
      l.shoeT = 1;
      l.shoe = pk({0x17171a, 0x5a2420});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 4 : 2;
      l.bagC = pk({0x6a2a20, 0x17171a, 0xa07a4a});
      break;  // skirt
    default:
      l.fem = true;
      l.topT = r.chance(.4f) ? 1 : r.chance(.5f) ? 5 : 0;
      l.top = pk({0xc25a78, 0x4a8a96, 0x8c2a2a, 0x8d9096, 0x5a4a8a, 0x26282e});
      l.pants = pk({0x4c638e, 0x2a3650, 0x26282e});
      l.baggy = r.r(1.05f, 1.3f);
      l.shoe = pk({0xd8d4ca, 0x26262a});
      l.bag = r.chance(.35f) ? 1 : r.chance(.4f) ? 4 : 0;
      l.hold = l.bag != 1 && r.chance(.4f) ? 1 + r.i(2) : 0;
      l.hatT = r.chance(.2f) ? 1 : 0;
      break;
  }  // woman in jeans
  if (l.fem) {
    l.beard = 0;
    l.bulk = r.r(.90f, 1.04f);
    l.scale = r.r(.90f, .98f);
    l.belly = 0;
    static const int HF[] = {1, 1, 4, 5, 9, 2, 1, 5};
    l.hairT = HF[r.i(8)];
    if (l.hairT == 2 && !dark) l.hairT = 1;
    if (l.hatT == 5) l.hatT = 0;
    if (l.hatT) l.hairT = 1;
  } else if (l.topT != 4 && l.topT != 3 && r.chance(.18f)) {
    l.belly = r.r(.6f, 1.1f);
    l.bulk = r.r(1.12f, 1.22f);
  }
  if ((l.topT == 3 || (l.topT == 2 && !l.open)) && r.chance(.45f)) {
    l.wear |= WR_SCARF;
    l.top2 = pk({0x9c3040, 0xb0a890, 0x34507a, 0x6a6f3a, 0x8a5a86, 0xb07a24});
  }
  someFace(l);
  return l;
}
static Look skaterLook() {
  Look l;
  l.hero = true;
  l.skin = rgb(0xb67f5a);
  l.top = rgb(0x155663);
  l.top2 = rgb(0x7c786e);
  l.longS = true;
  l.pants = rgb(0x33456a);
  l.shoe = rgb(0x26262b);
  l.sole = rgb(0xcfcabd);
  l.trim = rgb(0xc9c4b6);
  l.hair = rgb(0x2c1c12);
  l.hat = rgb(0xb02a1c);
  l.hatT = 1;
  l.topT = 0;
  l.baggy = 1.55f;
  l.beard = 3;
  return l;
}
static Look heroLook = skaterLook();  // what he wears today, see shopping.h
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
  float len() const { return k[n - 1].v[0]; }
};
static const PoseKey CK_JAB[] = {
    {{0, 0, .87f, .05f, .10f, 0, .15f, .25f, .16f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.09f, .06f, .86f, .08f, .10f, 0, -.05f, -.55f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .53f, .03f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.15f, .06f, .86f, .08f, .10f, 0, -.05f, -.50f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .51f, .02f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.32f, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
static const PoseKey CK_CROSS[] = {
    {{0, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.05f, .02f, .86f, .04f, .08f, 0, -.15f, -.15f, .20f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .22f, -.05f, -.05f, .05f, -.12f, .02f, -.02f}},
    {{.13f, .12f, .85f, .12f, .14f, 0, .55f, .80f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .54f, .04f, -.16f, 0}},
    {{.19f, .12f, .85f, .12f, .14f, 0, .55f, .74f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .52f, .03f, -.16f, 0}},
    {{.38f, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
static const PoseKey CK_HOOK[] = {
    {{0, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.10f, .04f, .80f, .10f, .20f, .10f, -.30f, -.45f, .20f, 0, .11f, 0, -.18f, 0, .13f, -.3f, .20f, -.05f, -.03f, .02f, -.22f, .16f, -.05f}},
    {{.20f, .16f, .90f, .02f, .02f, -.05f, .60f, .85f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .40f, .14f, -.20f, .10f}},
    {{.28f, .16f, .90f, .02f, .02f, -.05f, .60f, .90f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .34f, .24f, -.24f, .10f}},
    {{.55f, .06f, .88f, .03f, .08f, 0, .10f, .15f, .14f, 0, .10f, 0, -.12f, 0, .12f, -.1f, .18f, -.16f, -.02f, .14f, -.18f, -.03f, -.02f}}};
static const PoseKey CK_KICK[] = {
    {{0, 0, .88f, .03f, .08f, 0, 0, 0, .10f, 0, .09f, 0, -.16f, 0, .12f, -.3f, .20f, -.12f, 0, .16f, -.14f, 0, -.02f}},
    {{.13f, .05f, .88f, -.08f, .18f, -.05f, .30f, -.10f, .06f, 0, .06f, 0, .26f, .42f, .08f, -.35f, .24f, -.05f, .06f, .06f, -.18f, .14f, 0}},
    {{.21f, .14f, .91f, -.46f, .14f, -.12f, .70f, -.35f, .04f, 0, .05f, 0, .93f, 1.00f, .02f, .75f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.27f, .14f, .91f, -.42f, .14f, -.12f, .65f, -.30f, .04f, 0, .05f, 0, .90f, .95f, .02f, .70f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.40f, .04f, .88f, -.02f, .12f, 0, .15f, 0, .04f, 0, .08f, 0, .26f, .22f, .10f, 0, .18f, -.20f, .06f, .10f, -.28f, .08f, -.02f}},
    {{.56f, 0, .90f, .01f, .06f, 0, 0, 0, .05f, 0, .10f, 0, .05f, 0, .11f, 0, .10f, -.40f, .06f, .10f, -.40f, .06f, -.03f}}};
static const PoseKey CK_BAT[] = {
    {{0, 0, .87f, .04f, .08f, 0, .05f, -.35f, .16f, 0, .12f, 0, -.16f, 0, .14f, -.1f, .30f, -.05f, -.24f, .10f, .04f, .02f, -.02f}},
    {{.14f, -.04f, .85f, 0, .06f, .05f, -.35f, -1.0f, .20f, 0, .13f, 0, -.18f, 0, .15f, -.1f, .26f, .06f, -.34f, .0f, .12f, .12f, -.02f}},
    {{.25f, .12f, .86f, .10f, .16f, 0, .45f, .55f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.75f, .42f, -.10f, .02f, .50f, -.08f, -.22f, -.05f}},
    {{.33f, .12f, .86f, .10f, .18f, -.05f, .60f, 1.05f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.85f, .20f, -.06f, .24f, .34f, .0f, -.40f, -.05f}},
    {{.62f, .02f, .89f, .03f, .07f, 0, .05f, .0f, .12f, 0, .11f, 0, -.10f, 0, .12f, 0, .14f, -.34f, .03f, .12f, -.40f, .06f, -.03f}}};
static const PoseKey CK_LAND[] = {
    {{0, 0, .80f, .10f, .28f, 0, 0, 0, .10f, 0, .13f, 0, -.06f, 0, .13f, -.1f, .22f, -.12f, .24f, .22f, -.12f, .24f, -.20f}},
    {{.09f, -.02f, .58f, .22f, .55f, 0, 0, .05f, .10f, 0, .14f, 0, -.08f, 0, .14f, -.35f, .24f, -.34f, .22f, .26f, -.36f, .20f, -.30f}},
    {{.40f, 0, .90f, .02f, .08f, 0, 0, 0, .05f, 0, .11f, 0, -.04f, 0, .11f, 0, .10f, -.47f, .08f, .10f, -.47f, .08f, -.05f}}};
static const PoseKey CK_ROLL[] = {
    {{0, 0, .70f, .35f, .55f, 0, 0, 0, .10f, 0, .12f, 0, -.10f, 0, .12f, -.3f, .38f, -.10f, .02f, .38f, -.10f, .02f, -.5f}},
    {{.14f, .10f, .42f, 1.35f, .95f, .10f, 0, .2f, -.22f, .02f, .11f, -.9f, -.30f, .06f, .12f, -1.1f, .34f, .16f, .04f, .30f, .10f, .0f, -1.0f}},
    {{.29f, .18f, .31f, 2.95f, .95f, .10f, 0, .2f, -.02f, .68f, .10f, -2.3f, .06f, .72f, .12f, -2.5f, .28f, -.15f, -.02f, .26f, -.16f, -.02f, -2.4f}},
    {{.43f, .10f, .17f, 4.45f, .80f, 0, 0, 0, .42f, .46f, .10f, -4.6f, .36f, .40f, .12f, -4.8f, .30f, -.22f, 0, .28f, -.22f, 0, -4.4f}},
    {{.56f, -.02f, .36f, 5.60f, .70f, 0, 0, 0, .20f, .02f, .11f, -6.1f, .08f, 0, .12f, -6.28f, .30f, -.18f, .06f, .28f, -.2f, .05f, -5.9f}},
    {{.80f, 0, .90f, 6.283f, .10f, 0, 0, 0, .05f, 0, .11f, -6.283f, -.04f, 0, .11f, -6.283f, .10f, -.45f, .08f, .10f, -.45f, .08f, -6.33f}}};
static const PoseKey CK_UPBACK[] = {
    {{0, -.42f, .13f, -1.50f, .02f, 0, 0, 0, .40f, .05f, .12f, 1.30f, .38f, .06f, .14f, 1.25f, .05f, -.42f, .20f, .05f, -.42f, .20f, 1.3f}},
    {{.32f, -.40f, .13f, -1.05f, .30f, 0, 0, .15f, .26f, .0f, .13f, .45f, .36f, .02f, .15f, .8f, -.12f, -.36f, .24f, .10f, -.36f, .20f, .7f}},
    {{.60f, -.34f, .17f, -.38f, .45f, -.12f, 0, -.25f, .04f, 0, .14f, .05f, .20f, 0, .16f, .15f, -.16f, -.42f, .22f, .30f, -.26f, .10f, .2f}},
    {{.88f, -.15f, .42f, .25f, .50f, -.08f, 0, -.15f, .04f, 0, .13f, 0, -.06f, 0, .14f, -.45f, -.02f, -.48f, .18f, .30f, -.34f, .06f, 0}},
    {{1.12f, -.02f, .74f, .18f, .28f, 0, 0, 0, .05f, 0, .11f, 0, -.05f, 0, .12f, -.1f, .16f, -.44f, .10f, .20f, -.42f, .08f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_UPFRONT[] = {
    {{0, .02f, .12f, 1.50f, -.02f, 0, 0, 0, -.82f, .09f, .10f, -2.5f, -.80f, .09f, .13f, -2.5f, .16f, .14f, .14f, .16f, .14f, .14f, -.2f}},
    {{.30f, -.02f, .20f, 1.28f, -.22f, 0, 0, 0, -.72f, .03f, .10f, -1.7f, -.62f, .02f, .15f, -1.6f, .34f, .02f, .10f, .34f, .02f, .10f, .1f}},
    {{.58f, -.12f, .42f, .95f, -.02f, 0, 0, .10f, -.48f, 0, .11f, -1.2f, .02f, .06f, .15f, -.2f, .42f, -.22f, .06f, .40f, -.26f, .08f, .1f}},
    {{.84f, -.04f, .56f, .45f, .28f, 0, 0, .10f, -.34f, 0, .11f, -.95f, .16f, 0, .13f, 0, .30f, -.38f, .08f, .26f, -.36f, .04f, 0}},
    {{1.10f, .02f, .80f, .15f, .18f, 0, 0, 0, -.14f, 0, .11f, -.4f, .08f, 0, .12f, 0, .14f, -.46f, .08f, .16f, -.44f, .06f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
// Climbing: the root is carried up the wall by the caller; 0..1 is progress, hands are pinned to the edge until about .8.
static const PoseKey CK_CLIMB[] = {
    {{0, -.02f, .90f, .02f, .02f, 0, 0, 0, .10f, 0, .10f, 0, -.05f, 0, .11f, -.4f, .22f, .44f, .02f, .22f, .44f, .02f, .5f}},
    {{.22f, -.10f, .96f, -.05f, -.02f, 0, 0, .1f, .20f, .20f, .10f, .55f, -.02f, .02f, .11f, -.8f, .20f, .50f, .04f, .20f, .50f, .04f, .6f}},
    {{.48f, -.06f, .94f, .10f, .05f, .03f, .1f, -.1f, .06f, .12f, .10f, -.5f, .24f, .46f, .10f, .35f, .30f, .10f, .08f, .30f, .10f, .08f, .3f}},
    {{.70f, .04f, .86f, .50f, .28f, 0, 0, 0, .02f, .24f, .10f, -.9f, .28f, .42f, .14f, .1f, .28f, -.30f, .10f, .28f, -.30f, .10f, -.2f}},
    {{.86f, .02f, .60f, .42f, .40f, 0, 0, .1f, -.22f, .10f, .11f, -.9f, .14f, .02f, .13f, 0, .26f, -.40f, .10f, .26f, -.40f, .10f, -.1f}},
    {{1, 0, .90f, .03f, .08f, 0, 0, 0, -.05f, 0, .10f, -.1f, .06f, 0, .11f, 0, .10f, -.47f, .07f, .10f, -.47f, .07f, -.05f}}};
// Over a low wall or a fence: the left hand takes the weight while the legs swing across.
static const PoseKey CK_VAULT[] = {
    {{0, 0, .86f, .14f, .14f, 0, .1f, -.2f, .20f, .05f, .09f, -.1f, -.30f, .05f, .10f, -.9f, .36f, -.20f, .06f, .05f, -.36f, .16f, -.15f}},
    {{.30f, .02f, .98f, .28f, .22f, -.20f, .3f, -.3f, .0f, .38f, .02f, -.9f, .12f, .60f, .26f, -.5f, .16f, -.44f, .06f, .10f, -.12f, .34f, -.15f}},
    {{.62f, .04f, 1.02f, .10f, .28f, -.22f, .35f, -.4f, .34f, .60f, .02f, -.1f, .42f, .66f, .26f, .1f, -.16f, -.44f, .10f, .24f, .0f, .34f, -.15f}},
    {{1, 0, .82f, .10f, .22f, 0, 0, 0, .20f, 0, .11f, .1f, -.08f, .06f, .12f, -.3f, .12f, -.26f, .24f, .22f, -.16f, .24f, -.2f}}};
static const PoseKey CK_COWER[] = {
    {{0, -.02f, .60f, .16f, .62f, 0, 0, .05f, .10f, 0, .12f, 0, -.14f, 0, .12f, -.45f, .16f, .24f, -.06f, .14f, .28f, -.06f, -.7f}},
    {{1, -.06f, .36f, .22f, .86f, 0, 0, 0, .08f, 0, .12f, 0, -.16f, 0, .13f, -.8f, .06f, .20f, -.11f, .04f, .22f, -.11f, -1.0f}}};
static const PoseKey CK_HANDSUP[] = {{{0, 0, .947f, 0, .03f, 0, 0, 0, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .10f, .40f, .14f, .10f, .40f, .14f, 0}},
                                     {{1, 0, .932f, .02f, .02f, 0, 0, .04f, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .07f, .43f, .10f, .07f, .43f, .10f, -.05f}}};
static const PoseKey CK_FALLEN[] = {
    {{0, 0, .12f, -1.48f, .03f, 0, 0, .1f, .62f, .16f, .14f, .4f, .82f, .05f, .16f, 1.2f, .10f, -.38f, .24f, .20f, -.20f, .30f, 1.2f}},
    {{1, 0, .12f, -1.30f, .12f, .05f, 0, -.1f, .60f, .18f, .12f, .4f, .78f, .06f, .18f, 1.2f, .12f, -.30f, .20f, .24f, -.12f, .18f, 1.0f}}};
// What he does while nobody touches the controls.
static const PoseKey CK_STRETCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.8f, 0, .954f, -.04f, -.02f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .12f, .30f, .10f, .12f, .30f, .10f, .15f}},
    {{1.5f, 0, .967f, -.07f, -.08f, .06f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .02f, .52f, -.06f, .02f, .52f, -.06f, .45f}},
    {{2.2f, 0, .962f, -.06f, -.08f, -.07f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .0f, .52f, -.06f, .02f, .52f, -.06f, .40f}},
    {{3.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_WATCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.16f, -.14f, .06f, -.50f, .06f, -.40f}},
    {{1.6f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.15f, -.14f, .06f, -.50f, .06f, -.42f}},
    {{2.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_SHAKE[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{.8f, 0, .932f, 0, .08f, -.08f, -.1f, .1f, .04f, 0, .08f, 0, .02f, .12f, .16f, -.5f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{1.1f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.30f}},
    {{1.7f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
#define CLIP(a) \
  Clip { a, (int)(sizeof(a) / sizeof(a[0])) }
static const Clip CL_JAB = CLIP(CK_JAB), CL_CROSS = CLIP(CK_CROSS), CL_HOOK = CLIP(CK_HOOK), CL_KICK = CLIP(CK_KICK), CL_BAT = CLIP(CK_BAT),
                  CL_LAND = CLIP(CK_LAND), CL_ROLL = CLIP(CK_ROLL), CL_UPBACK = CLIP(CK_UPBACK), CL_UPFRONT = CLIP(CK_UPFRONT), CL_CLIMB = CLIP(CK_CLIMB),
                  CL_VAULT = CLIP(CK_VAULT), CL_COWER = CLIP(CK_COWER), CL_HANDSUP = CLIP(CK_HANDSUP), CL_FALLEN = CLIP(CK_FALLEN),
                  CL_STRETCH = CLIP(CK_STRETCH), CL_WATCH = CLIP(CK_WATCH), CL_SHAKE = CLIP(CK_SHAKE);
#undef CLIP

static PoseKey keyAt(const Clip &c, float t) {  // smooth through the keys, flat at both ends
  if (t <= c.k[0].v[0]) return c.k[0];
  if (t >= c.len()) return c.k[c.n - 1];
  int i = 1;
  while (c.k[i].v[0] < t) i++;
  const float *a = c.k[i - 1].v, *b = c.k[i].v;
  float h = b[0] - a[0], u = (t - a[0]) / h, u2 = u * u, u3 = u2 * u;
  PoseKey o;
  o.v[0] = t;
  for (int k = 1; k < KP_N; k++) {
    float ma = i > 1 ? (b[k] - c.k[i - 2].v[k]) / (b[0] - c.k[i - 2].v[0]) : 0, mb = i + 1 < c.n ? (c.k[i + 1].v[k] - a[k]) / (c.k[i + 1].v[0] - a[0]) : 0;
    if (i > 1 && (a[k] - c.k[i - 2].v[k]) * (b[k] - a[k]) <= 0) ma = 0;
    if (i + 1 < c.n && (b[k] - a[k]) * (c.k[i + 1].v[k] - b[k]) <= 0) mb = 0;
    o.v[k] = a[k] * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b[k] * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
  }
  return o;
}
static PoseKey mixKey(const PoseKey &a, const PoseKey &b, float t) {
  PoseKey o;
  for (int i = 0; i < KP_N; i++) o.v[i] = lerp(a.v[i], b.v[i], t);
  return o;
}
static BodyIn poseBody(vec3 p, float yaw, const PoseKey &key, const Look &L, float grip = 0) {
  const float *k = key.v;
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  b.shW = L.fem ? .158f : .185f;
  auto turn = [&](float a) { return U * cosf(a) + F * sinf(a); };
  auto front = [&](float a) { return F * cosf(a) - U * sinf(a); };
  float tl = k[KP_TILT], tb = tl + k[KP_BEND];
  vec3 ff = front(tl), sf = front(tb);
  b.up = norm(turn(tl) + R_ * k[KP_SIDE]);
  b.spine = norm(turn(tb) + R_ * (k[KP_SIDE] * 1.4f));
  b.hipR = norm(projPlane(R_ * cosf(k[KP_HTW]) + ff * sinf(k[KP_HTW]), b.up));
  b.shR = norm(projPlane(R_ * cosf(k[KP_STW]) + sf * sinf(k[KP_STW]), b.spine));
  sf = norm(projPlane(sf, b.spine));
  b.pelvis = p + F * k[KP_X] + U * k[KP_Y];
  b.look = F * cosf(k[KP_LOOK]) + U * sinf(k[KP_LOOK]);
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, *f = k + (q ? KP_RX : KP_LX), *h = k + (q ? KP_BX : KP_AX), pt = f[3], pv = sinf(pt) < 0 ? .13f : -.06f;
    vec3 d0 = norm(F + R_ * (o * .14f)), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt),
         at = p + F * f[0] + d0 * pv + U * f[1] + R_ * (o * f[2]), an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = ff + R_ * (o * .14f);
    vec3 sh = shoulderAt(b, q);
    (q ? b.haR : b.haL) = sh + sf * h[0] + b.spine * h[1] + b.shR * (o * h[2]);
    (q ? b.elbR : b.elbL) = -sf * .75f - b.spine * .55f + b.shR * (o * .55f);
    if (grip > 0) (q ? b.pmR : b.pmL) = restPalm(norm((q ? b.haR : b.haL) - sh + sf * .1f), sf, b.spine, q) * lerp(.07f, .112f, grip);
  }
  return b;
}
static Skel clipSkel(vec3 p, float yaw, const Clip &c, float t, const Look &L, float grip = 0) {
  BodyIn b = poseBody(p, yaw, keyAt(c, t), L, grip);
  if (&c == &CL_HANDSUP) b.pmL = b.pmR = yawDir(yaw) * .069f;
  return sized(solveBody(b), p, L.scale);
}
// Puts a hand somewhere definite. w 0..1 how much; pole: where the elbow points; palm: the way the palm faces (its length sets the grip, .11 is a fist).
static void reachTo(BodyIn &b, int q, vec3 target, vec3 pole, float w, vec3 palm = {0, 0, 0}) {
  vec3 &h = q ? b.haR : b.haL, &e = q ? b.elbR : b.elbL;
  h = lerp(h, target, w);
  e = lerp(norm(e), norm(pole), w);
  if (len(palm) > .01f && w > .5f) (q ? b.pmR : b.pmL) = palm;
}
// Turns a closed hand so that what it holds sticks out of the thumb side along t.
static void gripAlong(BodyIn &b, int q, vec3 t) {
  vec3 fd = norm((q ? b.haR : b.haL) - shoulderAt(b, q));
  vec3 pm = norm(cross(t, fd));
  (q ? b.pmR : b.pmL) = pm * (q ? .112f : -.112f);
}
// Both hands on a gun pointed along d. kick 0..1 is the recoil; small guns are held at arm's length, long ones close.
static void aimPose(BodyIn &b, vec3 d, bool smg, float w, float kick) {
  vec3 up = norm(projPlane({0, 1, 0}, d)), r = cross(d, up), ch = b.pelvis + b.spine * .36f;
  b.look = norm(lerp(b.look, d, w));
  vec3 f0 = norm(flat(d)), sr = cross(f0, vec3{0, 1, 0});
  b.shR = norm(lerp(b.shR, projPlane(sr + f0 * (smg ? -.30f : .10f), b.spine), w));
  b.hipR = norm(lerp(b.hipR, projPlane(sr - f0 * .12f, b.up), w * .6f));
  vec3 g = ch + vec3{0, smg ? .06f : .15f, 0} + d * (smg ? .30f : .48f) + r * (smg ? .149f : .05f) - d * (.07f * kick) + up * (.05f * kick);
  reachTo(b, 1, g, -up * .9f + r * .5f, w, -r * .112f);
  reachTo(b, 0, smg ? g + d * .13f - r * .03f + up * .012f : g - r * .055f - up * .035f - d * .01f, -up * .8f - r * .6f, w,
          smg ? up * .1f + r * .05f : r * .112f);
}

// ---- working with finished skeletons ---------------------------------------------
static const int8_t PARENT[J_N] = {-1,     J_PELVIS, J_CHEST,  J_NECK, J_HEAD, J_CHEST, J_SHL, J_ELL, J_CHEST, J_SHR, J_ELR, J_PELVIS,
                                   J_HIPL, J_KNL,    J_PELVIS, J_HIPR, J_KNR,  J_ANL,   J_ANR, J_ANL, J_ANR,   J_HAL, J_HAR};
// Between two poses, bone by bone, so that limbs keep their length on the way.
static Skel blendSkel(const Skel &a, const Skel &b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  Skel o;
  o.j[0] = lerp(a.j[0], b.j[0], t);
  for (int i = 1; i < J_N; i++) {
    int p = PARENT[i];
    vec3 u = a.j[i] - a.j[p], v = b.j[i] - b.j[p];
    float lu = len(u), lv = len(v);
    vec3 d = u * ((1 - t) / std::max(lu, 1e-5f)) + v * (t / std::max(lv, 1e-5f));
    if (dot(d, d) < 1e-4f) d = cross(u, vec3{.3f, .9f, .2f});
    o.j[i] = o.j[p] + norm(d) * lerp(lu, lv, t);
  }
  return o;
}
static Skel moved(Skel k, vec3 from, float y0, vec3 to, float y1) {
  quat q = qaxis({0, 1, 0}, y0 - y1);
  for (auto &p : k.j) p = to + qrot(q, p - from);
  return k;
}  // carries a pose along with a body that has moved and turned
