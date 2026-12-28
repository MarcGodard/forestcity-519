#pragma once
// ============================================================================
//  2. RENDERER
//     One vertex format, one "uber" material shader with procedural surfaces.
//     Frame: sun shadow cascades -> mirrored scene (puddles, water) -> HDR MSAA
//     scene -> ambient occlusion, bloom, sun shafts -> grade (or VHS look).
// ============================================================================

enum Mat : uint8_t {
  M_PLAIN,
  M_BRICK,
  M_ASPHALT,
  M_SIDEWALK,
  M_WINDOW,
  M_SHOPWIN,
  M_SIGN,
  M_METAL,
  M_WOOD,
  M_PLY,
  M_WATER,
  M_CLOTH,
  M_LEAF,
  M_FENCE,
  M_STONE,
  M_PAVER,
  M_GLOW,
  M_CARPAINT,
  M_SKIN,
  M_PAINT,
  M_ROOF,
  M_CORRUGATE,
  M_PANE,
  M_RUBBER,
  M_GRIP,
  M_GRASS,
  M_ROCK,
  M_RIVER,
  M_CURTAIN,
  M_FACADE,
  M_SCREEN,
  M_WEAR,
  M_HAIR,
  M_FLESH,
  M_BODY  // the last four only on people, see drawPerson: they have a program of their own, FM_BODY. For the rest see the renderer notes: M_FACADE and M_CURTAIN draw a whole wall of windows on one quad, M_SCREEN is a moving video billboard
};

static const int LX = 7, LY = 3, LZ = 4, LN = LX * LY * LZ;  // soft-body lattice: nodes along the length, height and width of a vehicle

struct Vtx {
  vec3 p, n;
  vec2 uv;
  uint8_t c[4];
  uint8_t m[4];
  uint8_t lod = 0;  // 1: only in the finest level, 2: only in the coarser ones, whole. See cook()
};  // m = material, roughness, emissive, parameter
struct Finish {
  vec3 col{.8f, .8f, .8f};
  Mat mat = M_PLAIN;
  float rough = .7f, emis = 0, param = 0;
};
struct Mesh {
  std::vector<Vtx> v;
  std::vector<uint32_t> i;
  void clear();



};
struct Ring {
  vec3 c, a, b;
  vec3 col;
  Mat mat = M_CLOTH;
  float rough = .85f;
};  // ellipse cross-section used by lofts

Finish S(vec3 c, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0);








Finish S(unsigned h, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0);

struct MB {  // mesh builder: writes into a Mesh through a transform
  Mesh *out;
  mat4 X;
  Finish st;
  uint8_t lod = 0;  // see Vtx
  bool animated;  // the scene can queue a pose. Building a static model still needs its vertices here.
  explicit MB(Mesh *m, bool animate = false);
  static uint8_t b8(float f);
  uint32_t vert(vec3 p, vec3 n, vec2 uv);
















  void tri(uint32_t a, uint32_t b, uint32_t c);




  // Counter-clockwise quad seen from outside. UVs default to metres measured along the edges.
  void quad(vec3 a, vec3 b, vec3 c, vec3 d);


















  void quadUV(vec3 a, vec3 b, vec3 c, vec3 d, vec4 r);








  void box(vec3 c, vec3 h, int skip = 0);








  void bbox(vec3 lo, vec3 hi, int skip = 0);
  void roundBox(vec3 c, vec3 h, float r);
































  void cyl(vec3 a, vec3 b, float r0, float r1, int seg = 12, bool caps = true);





























  void tube(const std::vector<vec3> &p, float r, int seg = 8);



  void ball(vec3 c, vec3 r, int seg = 14, int ring = 9);














  // A leafy crown to look at from afar: three upright pictures of one crossing each other and one lying flat, shaded like a ball. e: half sizes.
  void crown(vec3 c, vec3 e, vec3 col, float turn = 0);
















  // Smooth surface through a list of elliptical rings; the workhorse behind people, cars and cloth.
  void loft(const Ring *rg, int n, int seg = 12, bool caps = true, float pw = 1.f);













































};

// ---- scene shaders: sky, haze, reflections, lamps and every procedural material ----

// Shared by every stage that needs light, sky or weather. The Frame block is filled once per frame by Renderer::environment().
extern  const char *GLSL_COMMON ;

// Attributes 5..9 place an instance: rows of its matrix, paint colour (w: use it) and 1 + its row in the deformation texture. Static tiles leave them at their
// constant defaults.
extern  const char *VS_SCENE ;

// Foliage picture (Renderer::makeLeaves), shared by the scene and the shadow maps. Layers: 0 a branch of small leaves, 1 a twig of big ones, 2 a closed hedge
// that tiles, 3 the crown of a whole tree, 4 leaves lying about. The parameter of M_LEAF picks one: 0 a card (one picture per unit of uv, turned over by its
// whole part; small cards get big leaves), .25 litter, .5 crown, 1 hedge.
// In winter 5 and 6, bare twigs, take the place of 0, 1 and 3. Of the trees of a city pack, foot of the picture where it grows from: .65 a bough of maple, 7, bare 8;
// .85 a bough of spruce, 9; .92 a whole spruce, 10; .78 reeds with their plumes, 11.
extern  const char *LEAF_GLSL ;

// The scene shader is compiled once per family of materials (P_BASE, P_GROUND, P_WALL, P_RICH, P_CUT, P_PANE, and P_BODY for people): small programs keep far more pixels in flight on
// the GPU than one that knows everything. LOW: the mirror image in puddles.
extern  const char *FS_SCENE ;
// ---- helper, particle and post shaders ----

extern  const char *FS_DEPTH ;

// Into the shadow map close by, first: what stands far towards the sun, out of the map of 48 m. A low sun shines through whole woods, and drawing them all at a
// centimetre a texel took 20 ms. At 120 m a real shadow has an edge a metre wide, so five centimetres and a little scatter are still sharper than it should be.
extern  const char *FS_FARCAST ;

extern  const char *VS_FULL ;

extern  const char *FS_SKY ;

extern  const char *VS_PART ;
// kinds: 0 water drop, 1 vapour or dust, 2 spark, 3 leaf, 4 water jet (q.y = seconds in flight), 5 falling water sheet, 6 flame, 7 mark on the ground, 8
// contact shadow, 9 crumbs of glass and trim, 10 column of light over a marker
extern  const char *FS_PART ;

// Every street lamp of a city pack too far off to be a lamp: a point some pixels wide, so that it neither goes out nor sparkles in flight. Beyond FAR_K metres it grows
// dimmer, or they would run into one bright line towards the horizon.
extern  const char *VS_LAMP ;
extern  const char *FS_LAMP ;

// Falling rain: in boxes that travel with the camera, placed from their number alone. A drop has no light of its own: in it one sees the sky and the street upside down, so it is
// a faint grey before a dark wall and all but gone before the sky. Only against a lamp, a headlight or a lit window it flashes. The first ones fall, then come splashes on the
// ground, then what drips from awnings and canopies. dry looks at a streak's lower end (.0008 of the roof map = 37 cm), else tails hang out of ceilings.
extern  const char *VS_RAIN ;
extern  const char *FS_RAIN ;

// Trees out there once their surface is gone: lines of even width on the screen. aA to aB is one of them, aQ: which side of it, which end.
extern  const char *VS_WIRE ;
extern  const char *FS_WIRE ;
// The four samples of a pixel become one, the bright ones held back: by plain light a lamp or a glint a hundred times brighter than white makes white every pixel
// of which it covers a corner, and such edges flicker as one moves. Alpha of water has 4 added, so its mean with the shore means nothing: what mirrors is averaged
// without the 4 (squared, as FS_SSRMIX uses it) and the 4 comes back. Else a dotted line of black and white runs round every water and all that stands before it. Glass and smoke before water pull alpha below 4: that mirrors nothing.
extern  const char *FS_JOIN ;
extern  const char *FS_LINZ ;
// Reflections on wet streets and water: follows the mirrored ray through the picture itself, half size. What it cannot find there comes from the sky and the
// stand-in canyon.
extern  const char *FS_SSR ;
extern  const char *FS_SSRMIX ;
// Only to count: is there anything in the picture that mirrors it?
extern  const char *FS_PROBE ;
// Light scattered by the air between the eye and what it sees, half size: halos around lamps and the beams of headlights. uL: place and beam (cosine of its
// half angle, 0 all round), colour, direction of each of the strongest lights in view.
extern  const char *FS_AIR ;
extern  const char *FS_COPY ;
// The eye's own exposure: brightness of the picture, weighted to its middle and the ground, smoothed over time in a single pixel. uRate 1 takes the new value
// at once.
extern  const char *FS_METER ;
// How much sky stands over a place, between houses and under trees. Told from a picture of all that stands, taken from above: the angle up to the roofs in twelve directions.
// r: share of the light of the whole sky that comes down to the ground, g: metres above it from which the sky is open, b: height of the ground
extern  const char *FS_OPEN ;
extern  const char *FS_AO ;
extern  const char *FS_BLUR ;
extern  const char *FS_DOWN ;
extern  const char *FS_UP ;
extern  const char *FS_POST ;

// The mirror over the windscreen: what is behind the car, in a dark frame with round corners.
extern  const char *FS_REAR ;

extern  const char *VS_UI ;
extern  const char *FS_UI ;

struct Prog {
  GLuint id = 0;
  std::vector<std::pair<std::string, GLint>> loc;
  GLint u(const char *n);






  void use();
  void f(const char *n, float a);
  void i(const char *n, int a);
  void v2(const char *n, float a, float b);
  void v3(const char *n, vec3 a);
  void m(const char *n, const mat4 &a);
};
// Every sampler keeps one texture unit for good, so a pass only binds what changes.
enum Unit { TU_NOISE, TU_ATLAS, TU_REFL, TU_SHADOW, TU_WEAR, TU_LDAT, TU_LIDX, TU_WAVE, TU_WORDS, TU_DEF, TU_A, TU_B, TU_C, TU_D, TU_E, TU_LEAF, TU_METER, TU_REAR, TU_ICE, TU_FAR, TU_COVER, TU_STREW, TU_MOON, TU_MILKY, TU_OPEN, TU_FACE, TU_BODY };
extern  bool gLawn ;  // a city pack's lawns: darker than the parks of the built-in New York
       void gaveUp(const char *kind, const char *name, const char *log);  // report.h
GLuint compileStage(GLenum t, const char *name, const char *src, bool common, std::string defs);

















Prog makeProg(const char *name, const char *vs, const char *fs, const std::string &defs = "", bool vsCommon = false, bool fsCommon = true, const char *const *capture = nullptr);
































// Side planes of a view volume; meshes are skipped chunk by chunk when they fall outside.
struct Cull {
  vec4 p[5];
  int n;
  Cull(const mat4 &a, bool persp) : n(persp ? 5 : 4) {  // shadow volumes only use the four sides (casters may sit nearer the sun)
    const float *m = a.m;
    for (int i = 0; i < n; i++) {
      int r = i / 2;
      float s = i & 1 ? -1.f : 1.f;
      vec4 q{m[3] + s * m[r], m[7] + s * m[4 + r], m[11] + s * m[8 + r], m[15] + s * m[12 + r]};
      float l = 1 / len(vec3{q.x, q.y, q.z});
      p[i] = {q.x * l, q.y * l, q.z * l, q.w * l};
    }
  }
  void within(vec3 sn, float far_);  // shadow volumes: nothing further towards the sun than this
  bool out(vec3 c, vec3 h) const;






  bool out(vec3 c, float r) const;






};

// What tall walls hide: a small picture of 1 / distance, drawn on the CPU from the big walls nearest the camera. Whatever lies wholly behind it is never sent
// to the GPU.
struct Veil {
  static const int VW = 320, VH = 192, BK = 8;
  std::vector<float> z, lo;
  mat4 M;  // z: per pixel; lo: smallest value of each 8 x 8 block
  void begin(const mat4 &vp);




  vec4 clip(vec3 p) const;



  static vec3 pixel(vec4 c);



  void wall(const vec3 *p);








































  void finish();








  bool hides(vec3 c, vec3 h) const;























};

// Families of materials, one shader each. Ground never casts shadows; panes are blended last.
enum Fam : uint8_t { FM_BASE, FM_GROUND, FM_WALL, FM_RICH, FM_CUT, FM_PANE, FM_BODY, FM_N };
Fam famOf(uint8_t m);


































struct GVtx {
  vec3 p;
  uint32_t n;
  vec2 uv;
  uint8_t c[4], m[4];
};  // what the GPU gets: 32 bytes, normal in 10 bits an axis
static const int LODS = 4;
extern  const float LOD_SIZE[LODS] ;  // levels of detail: parts below this size in metres are gone and points closer than it are merged
struct Chunk {
  vec3 c, h;
  uint32_t first[LODS], n[LODS];
  Fam fam;
};  // centre, half size, index range of each level
struct Cooked {
  std::vector<GVtx> v;
  std::vector<uint32_t> i;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  vec3 lo, hi;
};  // a mesh sorted for the GPU, and the corners of its biggest walls; made on any thread
// Finds equal keys: same(i, j) compares two items, hash(i) mixes one; returns for each item the first one equal to it.
template <class H, class E>
static std::vector<uint32_t> firstOf(uint32_t n, H &&hash, E &&same) {
  uint32_t cap = 16;
  while (cap < n * 2) cap *= 2;
  std::vector<uint32_t> tab(cap, ~0u), o(n);
  for (uint32_t i = 0; i < n; i++) {
    uint32_t h = hash(i) * 2654435761u;
    for (h = (h ^ h >> 15) & (cap - 1);; h = (h + 1) & (cap - 1)) {
      if (tab[h] == ~0u) {
        tab[h] = o[i] = i;
        break;
      }
      if (same(tab[h], i)) {
        o[i] = tab[h];
        break;
      }
    }
  }
  return o;
}
struct Cell3 {
  int x, y, z;
  bool operator==(const Cell3 &o) const;
  uint32_t mix() const;
};
std::vector<Cell3> cellsOf(const Mesh &m, float k);







static const uint8_t TWIG = 240;  // the roughness that marks them, see Kit::grownTree()
// Coarsest level at which each triangle still shows, judged by the whole connected piece it belongs to: a small box counts as small, a sliver of a wall does
// not.
std::vector<uint8_t> partLevels(const Mesh &m);































// Sorts triangles by family and cell, turns them to face along their normals, and adds the coarser levels, which use the same vertices. grain: cell size in
// metres, 0 for a single cell; lod: false for meshes that are rebuilt every frame.
Cooked cook(const Mesh &m, float grain, bool lod = true, const std::vector<uint32_t> *own = nullptr);



































































































































// The short form of cook() for the mesh of all that moves, which is made anew for every picture: one part per family, a single level, one box around
// everything, and the memory is kept.
void brew(const Mesh &m, Cooked &o);

















































struct InstV {
  float m[12];
  float tint[4];
  float def, pad[3];
};  // one instance as the vertex shader reads it
struct GpuMesh {
  int posed = -1;  // first vertex in the shared buffer of posed people, already in world space
  GLuint vao = 0, vb = 0, ib = 0;
  mutable GLuint vaoI = 0;
  GLsizei n = 0;
  size_t bytes = 0;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  bool lies = false;  // too low for a shadow or a mirror, see turf.h
  vec3 c, h;  // vaoI: the same buffers with per-instance attributes; wall: big walls, three corners each; c, h: bounds
  void layout(GLuint &a) const;











  void bind();








  void known(const Cooked &m);









  void commit(const Cooked &m, bool dyn = false);







  // The same a piece at a time, for a mesh that nobody sees yet: at most room bytes now. at: how far it has come. True once all of it is there.
  bool send(const Cooked &m, size_t &at, size_t &room);
















  void upload(const Mesh &m, bool dyn = false);




  // small things that move or repeat; tiles are cooked with a grain
  void free();












  // Draws k instances of one family, whose data starts at byte `at` of the instance buffer.
  void instances(GLuint ivb, size_t at, int k, int fam, int lod) const;

















};

#include "skinning.h"

struct Target {
  GLuint fb = 0, tex = 0, depth = 0;
  int w = 0, h = 0;
};
GLuint makeTex(int w, int h, GLenum ifmt, GLenum fmt, GLenum type, const void *px, bool lin = true, GLenum wrap = GL_CLAMP_TO_EDGE);










void mips();





struct View {
  vec3 eye, at;
  float fov = 1.0f, roll = 0;
  vec3 up{0, 1, 0};
  float dof = 0, focus = 6, vhs = 0, fade = 1, sat = 1.04f;
  vec3 keep;
  float low = 0;
  bool live = false;
  int tailCam = -1;  // vehicle carrying the reversing camera
  uint32_t trailerGen = 0;  // still in the shot while the camera returns to the tractor
};  // live: the camera behind the player. What moves in between it and keep, or the point low metres below, is drawn thin
struct Puddle {
  float x, z, r, sq;
};
struct PartV {
  float px, py, pz, s;
  uint8_t c[4];
  float qx, qy, k, pad;
};

// Time of day and weather. hour runs 0..24; everything that changes with it reads it here.
struct Env {
  static constexpr float FAST = 1 / 3.f;  // game minutes per real second when he plays alone: twenty times as fast as life
  float hour = 17.1f, rain = 0, wet = 0, fog = 0;
  bool live = false;  // in a shared world hour and day are those on the clocks of London, and nothing he does moves them, see Net::tock
  float utc = 0;      // then: how far those clocks are ahead of UTC, as the server says; 0: worked out from the date
  float rail = 0;     // then: hour and number of the trains' own day, which goes on at FAST, or one would come by every two hours
  int railDay = 0;
  bool calm = false;  // alone: he waits for a bus or rides one, and the clock goes as in life, see buses.h
  float pace = 1;     // then: a late bus slows the clock down a little, and is on time again
  double lag = 0;     // hours the trains have got ahead of it meanwhile
  float rate() const;
  float railHour() const;
  int railDate() const;
  enum Season { SPRING, SUMMER, AUTUMN, WINTER };
  int day = 0;          // the date, in days since 1970
  int season = AUTUMN;  // follows from it, see Front::apply
  bool real = false;    // the sun goes by the date, else by what suits the season
  float snow = 0;       // how much of it lies about, 0 .. 1: the shaders draw it, and whatever slides may ask
  float white = 0;      // whether what falls is snow
  float cloud = 0, temp = 10;  // of all this decides weather.h
  float water = 0;      // of wet, what everybody in one world agrees on: ice follows from it
  vec3 ice;             // how far ice has formed where water lies: x on bridges, y on roads, z on those that are salted. See Weather::freeze, Snow::ice
  bool rose = false;    // seen through pink glasses
  float late() const;  // hours the sun sets later than in autumn, and rises earlier
  float dec() const;
  float slept = 0;  // minutes gone by at a stroke, until the phone has taken note
  double fine = 0;  // the hour to the last bit
  float seen = -1;  // hour as pass() left it
  void pass(float minutes);







  static std::string clock(float h);



  static int dayOf(int y, int m, int d);




  static void dateOf(int day, int &y, int &m, int &d);






  static int yearDay(int day);




  float leafDay() const;  // for the trees, see leafLife() in LEAF_GLSL
  static int seasonOf(int day);





  static std::string date(int day, bool week = true);





  static int weekday(int day);  // 0 is Sunday
  // London, Ontario: clocks go forward on the second Sunday of March and back on the first of November.
  static float clockOf(int day, float h);






  // The other way round: the hours of that day at which the upper rim of the sun comes up and goes down.
  static vec2 daylight(int day);









  // Towards the sun over London, x east and z south: the usual short formula, good to a hundredth of a degree: quick, for all who only want to know how high he stands. The sky itself goes by heavens().
  static vec3 overhead(int day, float h, float zone);




  float ahead() const;  // of the sun of orb() before the clocks of London, in a shared world
  vec3 sunAt(int d, float h) const;




  // 0 by day .. 1. In a city pack as deep as the sun stands: street lamps come on some fifteen minutes after sunset, as London's do.
  float night() const;









  bool lamps() const;
  bool dim() const;  // whoever drives has his lights on
  float air() const;  // degrees outside, for a thermometer
  // New York: towards the sun as seen from the turned Manhattan grid in late summer: it sets over New Jersey. In the afternoon it
  // lags a little to the south, so that it still reaches into the cross streets.
  static vec3 orb(float hour, float dec);







};
extern  Env gEnv;

// Sun, moon, planets and stars as they stand over the city at this moment, see heaven.h. In a shared world that is the sky of the real London at this minute.
// New York has it for the evening of 21 September 2002; only its sun goes its own way, see Env::orb().
const Heaven::Now &heavens();













// Colours of sky and light by the height of the sun, in linear HDR units; blended between rows.
enum Pal {
  PA_HOR,
  PA_HOR2,
  PA_MID,
  PA_MID2,
  PA_ZEN,
  PA_GLOW,
  PA_HAZE,
  PA_HAZE2,
  PA_UP,
  PA_DOWN,
  PA_SIDE,
  PA_BACK,
  PA_CLOUD,
  PA_CLOUD2,
  PA_RIM,
  PA_SUN,
  PA_N
};  // horizon on the sun's side and opposite, the same further up, zenith, glow around the sun, haze likewise, ambient light from above, below, the sun's side
    // and behind, clouds lit, shaded and rimmed, sunlight
struct SkyKey {
  float e, exp;
  vec3 c[PA_N];
};  // e: degrees above the horizon; exp: exposure
extern  const SkyKey SKY[8] ;

struct Light {
  vec3 p, c;
  float r;
  vec3 d;
  float cone;
};  // point light when cone is 0, else a spot along d with cos half-angle cone
struct FrameU {
  mat4 sh[4];
  vec4 pal[18], pud[16], rip[8];
  vec4 sunT, sunC, sky, moon, envA, envB, grid, fog, rainP;
  mat4 rainM;
  vec4 seas, edge, edgeK, hor[8], ice, year, dome, openK, out;
};  // the shaders' Frame block, std140

// Everything as large as the picture but the samples, which are two thirds of it, see Renderer::samples. One set for each step of the sharpness; what has been made is kept.
struct Targets {
  int W = 0, H = 0, made = 0;
  static const int BL = 5;
  Target hdr, refl, zT, ssrT, aoT, aoB, airT, bloom[BL];
};

#include "night.inc"

struct Renderer : Targets {
  Night night;
  static const int SM = 2048, CASC = 4, GRID = 96, LMAX = 480, DMAX = 160, KITS = 40 /* customized cars in one picture */, KITROWS = 5;
  static constexpr float CELL = 7;  // shadow map size and cascades, light grid cells and their size in metres, lights and bent vehicles per frame
  bool pack = false;
  float hor[32] = {};  // how high the buildings stand round the camera, see World::horizon
  Prog open, scene[FM_N], low[FM_N], cover, seen, depth, depthCut, farCast, sky, part, rainP, linz, joinP, ssr, ssrMix, probe, air, copy, meter, ao, blur, down, up, post, ui;
  GpuMesh dyn;
  Skinning skin;
  std::vector<const GpuMesh *> statics, glassy;
  struct Fade {
    std::vector<const GpuMesh *> m;
    float k;
    bool rest;
  };
  std::vector<Fade> fades;  // fades: pairs of meshes changing places in the main view. The first covers k of each pixel's samples, the other the rest
  std::vector<Light> lights;
  int statVer = 0;
  GLuint farPic = 0, farCover = 0, farStrew = 0;  // the whole city from the air, see World::farPicture and cityCol()
  void farPicture(int w, int h, const std::vector<uint8_t> &px, const std::vector<uint8_t> &cover, int n, const std::vector<uint8_t> &strew, vec4 k);












  GLuint noise = 0, wear = 0, wave = 0, atlas = 0, font = 0, words = 0, emptyVao = 0, ubo = 0, ivb = 0, defTex = 0, leaf = 0, lDat = 0, lIdx = 0, smTex = 0,
         smFb[CASC] = {}, keepTex = 0, keepFb[2] = {}, roofTex = 0, roofFb = 0, highTex = 0, highFb = 0;
  struct Rear {
    bool on = false;
    vec3 up;
    bool seat = false, over = false;
    float snow = 0;
    bool sides = false;  // tall mirrors only, also shown side by side over the hood
    struct Glass {
      vec3 eye, at;
      bool present = false;
      float clip = 0;
    } glass[3];  // left, right, inside
  } rear;  // what the driver sees over his shoulder, asked for anew every picture
  Target rearT;
  struct {  // past the border of a city pack, set by edge.h for every picture. k: uEdgeK
    vec4 box{0, 0, 0, 0}, k{0, 0, 0, 0};
    struct Wire {
      vec3 p;
      float h;
      bool cone;
      float a;
    };
    std::vector<Wire> wire;  // trees: foot, height, spruce or crown, how bright
    GLuint vao = 0, vb = 0;
    GLsizei n[2] = {};
  } edge;
  Prog wireP;
  void wires(const mat4 &vp, vec3 eye, float w, float h);












































  Prog rearP;
  Target eyeT;
  GLuint seenQ[3] = {};  // whether something mirrored in the last pictures: most dry ones have nothing, and need none of that work
  int seenAt = 0;
  bool seenOn[3] = {}, mirrors = true, asked = false;
  bool glassLooks = false;  // drops or snow on a windshield, which look into the smaller copies of the picture before
  void look();
















  std::vector<Targets> kept;  // the sets for the other steps
  bool plenty = false;        // of memory on the card: else no more than two of them
  vec3 lastEye{1e9f, 0, 0};
  float lastHour = -9, lastT = 0, beams = 1;
  vec4 cab[3];  // axes of the vehicle the camera is in, each over half its size, w: less its middle. Nothing falls in there
  Prog lampP;
  GLuint lampVao = 0, lampVb = 0;
  int lampN = 0;
  void farLamps(const std::vector<vec4> &at);









  GLuint partVao = 0, partVb = 0, uiVao = 0, uiVb = 0;
  vec3 sun{0, 1, 0}, sunCol, shSun{0, 0, 0};
  float exposure = .94f, scale = 1;
  std::vector<Puddle> pud;
  vec4 rip[8];
  float nearZ = .16f;  // farther only in a picture from above, see Game::chartOf
  static constexpr float farZ = 6000;
  bool flatLight = false;  // no shadows, for the same
  FrameU fr;
  std::vector<PartV> parts;
  struct Inst {
    const GpuMesh *m;
    mat4 x;
    vec4 tint;
    int def, thin;
  };
  std::vector<Inst> insts;
  int thin = 0;  // thin: how many of a pixel's four samples to leave out, for things that stand in the way of the camera
  // Queue a mesh for this frame. tint.rgb multiplies car paint (tint.w > 0 turns it on); def is a row of the deformation texture, or -1.
  void inst(const GpuMesh *m, const mat4 &x, vec4 tint = {1, 1, 1, 0}, int def = -1);
  // Uploads one vehicle's lattice for this frame (displacement of each node in the body frame, metres; node (i, j, k) is at index (i * LY + j) * LZ + k) and
  // returns the row to pass to inst(), or -1 when the frame is full.
  std::vector<vec4> defs;
  int defN = 0;
  int defRow(vec3 half, float cy, const vec3 *d);






  // The paint of one customized car for this frame, see coat(). Returns the w that its colour takes, or 1, plain paint, when there is no room left.
  std::vector<vec4> kits;
  int kitN = 0;
  float kitRow(const vec4 *q);





  // Queue a light for this frame. col: linear light on a surface close to it (1 is a pool under a street lamp, daylight is about 3; it falls to a third a
  // quarter of the way out). r: reach in metres. d, cone: spot direction and cosine of its half angle; leave out for a point light.
  void light(vec3 p, vec3 col, float r, vec3 d = {0, 0, 0}, float cone = 0);

  vec4 outage;  // x, z, radius: no lamp and no window burns there; w: 1, or how far it has gone out
  float power(vec3 p) const;
  std::vector<vec4> bulbs;  // w: 1 a yellow one
  enum { ICE = 256 };  // squares of 2 m to a side of the chart of where ice forms, see Snow::chart. It goes round and round
  vec4 ice;
  std::vector<vec4> iceMap = std::vector<vec4>(ICE * ICE);
  // Height of the ground about the eye, by half metres, 64 x 64 of them that go round: where drops burst. See Wet in windshield.h
  std::vector<float> wetY = std::vector<float>(64 * 64, -1e4f);
  bool wetNew = false;
  GLuint wetTex = 0;
  std::function<void(const mat4 &, vec3, float, float)> wetGlass;  // drops on the windows of cars, see windshield.h
  bool iceNew = false, iceAgain = false;  // Again: all of it anew
  GLuint iceTex = 0;
  static bool amber(float x, float z);  // by the foot of the lamp. In London three in four are white by now
  void lamp(vec3 p, vec3 foot);  // the standard street lamp; p: its bulb
  void lampLights(vec3 eye);





  // farther away lampGlow in the shaders takes over

  void init(const std::function<void(float)> &show);











































































































  void makeNoise();















































  void makeWear();






































































  void makeWaves();








































  GLuint faceT = 0, bodyT = 0, castT = 0;
  // The maps of people, see bodies.h: big ones for the face, the others one layer each. metre: how much cloth a layer covers
  void people(const std::vector<std::pair<int, const uint8_t *>> &map, const std::vector<float> &metre, int lash);



















  void makeLeaves();





















































































































































































  // Height of the mirror plane: the street, the raised park or the fountain pool, whichever water is closest in view.
  float mirrorPlane(vec3 eye, vec3 fwd) const;












  // Screen rectangle, in mirror-texture pixels, that covers the skate block's visible puddles. Returns false when there are none within sight.
  bool mirrorRect(const mat4 &VP, vec3 eye, int *rc) const;
































  static Target makeTarget(int w, int h, GLenum fmt, bool dep);













  static void freeTarget(Target &t);







  // Four samples a point, 200 MB on a wide screen: made once, large enough for full sharpness, and only a corner of them is used when the picture is softer. Passes
  // that read them go by the pixel and never ask how large they are.
  GLuint msFb = 0, msCol = 0, msDep = 0;
  int msW = 0, msH = 0;
  void samples(int w, int h);
















  static constexpr int PIECES = 7;
  // Makes piece t.made. Each is cleared at once: the driver finds the memory only when something is drawn into it.
  static void piece(Targets &t);
































  static void wipe(Targets &t);




  float aim = 1;  // the sharpness that is being made ready
  void sharpness(float s);
  static constexpr float STEP[] = {1, .93f, .87f, .81f, .76f, .72f, .66f, .60f, .55f};
  static float under(float s);




  static bool near_(const Targets &t, int w, int h);
  Targets *setOf(int w, int h);




  // The driver takes up to 9 ms to find room for one of the large ones, so a step that was never used before gets one a picture while the old set is still
  // in use. True once all are there.
  bool make(int w, int h);






  // Asked for before every picture.
  void prepare(int w, int h);







  void resize(int w, int h);




















  // While the loading picture stands: the sets for every step a fast screen may ask for, 300 MB on a wide one, where the card says that it has plenty.
  void stock();










  static void tex(int u, GLenum t, GLuint id);



  static void common(Prog &p, vec3 cam, float w, float h);




  void full(Target &t);





  // ---- light and weather of this moment -----------------------------------
  static float byHour(const float (*k)[2], int n, float h);




  void environment();










































































































  // Lights go into a texture, and each 7 m cell of a grid around the camera lists the ones that reach it.
  void gridLights(vec3 eye);













































































  // Picks the fifteen lights that glow most in the air in front of the camera, by what they add to it: signals and lit windows add nothing and must not take a place. The weakest
  // of them fade out, and every light keeps its share from picture to picture and only eases to another, or one more car dims a row of street lamps at once.
  void airLights(vec3 eye, vec3 fwd);













































  // ---- geometry -------------------------------------------------------------
  struct Run {
    GLuint vao;
    uint32_t first, n;
    float d;  // metres from the eye
  };
  std::vector<Run> runs[FM_N];
  // Collects the index ranges of whatever a view can see, one list per family, neighbours joined. Detail finer than fine metres, or than small times its
  // distance from eye, is left out.
  void see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, const vec3 *sun = nullptr);























  static int level(float size);



  // the coarsest level whose losses stay below this size
  static void solidSides(int f, bool mirrored, bool both = false);





  // walls and roads are closed bodies: their far sides need no drawing
  static void still();





  // identity placement for meshes that are not instances
  void play(int f) const;












  struct Batch {
    const GpuMesh *m;
    int at, n, lod;
  };
  std::vector<InstV> iv;
  std::vector<vec4> sph;
  // Sorts the queue by mesh so that every pass can draw each mesh once.
  void sortInsts();









  Veil veil;
  std::vector<vec4> air_;                                // what FS_AIR needs: the lights in view that show in the air
  void hang(const Cull &cu, const mat4 &vp, vec3 eye);


























  // Instances inside a view, grouped by mesh and detail. small and fine as in see(); whole things below these sizes go as well.
  std::vector<Batch> pick(const Cull &cu, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, int only = -1);



































  void play(const std::vector<Batch> &b, int f) const;
















  // ---- shadows ---------------------------------------------------------------
  // Cascade 0 hugs the player and is drawn afresh. The still parts of 1 and 2 are kept and only the moving things added; 3 covers the skyline and holds nothing
  // that moves.
  bool farTurn = false;
  struct Casc {
    mat4 M;
    vec3 at{1e9f, 0, 0}, sun;
    int ver = -1, age = 0;
  };
  Casc cs[CASC];
  static mat4 sunView(vec3 ctr, vec3 sn, float r);








  static constexpr float NEAR_SUN = 120;  // at 60 the shadow of a bare tree across the street lost its light spots, at 200 a wood in the evening costs four times as much
  // Is the map close by wholly inside the one of 48 m? Not when the camera is far behind him.
  bool farCasters(const mat4 &near_);














  void cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine, bool under = false, const vec3 *sun = nullptr, const vec3 *from = nullptr);


























  // ---- profiling, and the resolution the main loop should use ----------------
  // scale follows the GPU's own time: down in steps when a frame needs more than the budget, back up when there is plenty to spare.
  GLuint tq[4] = {};
  int tqAt = 0;
  bool tqOn[4] = {};
  float gpuMs = 0;
  int calm = 0, stale = 0;  // stale: readings still to come for pictures of the sharpness before
  float budget = 13.5f, least = .55f;  // ms, and how far down scale may go
  bool dozing = false;  // dozing: only a few pictures a second are made and the chip runs at its slowest, which says nothing about what it can do
  int tqTurn = 0;       // only one picture in four is timed: asking costs a break in the GPU's work
  void clockStart();


















  void clockStop();





  bool lite =
      false;  // the last resort for slow graphics: coarser meshes sooner, no mirrored scene, no beams of light, no reflections of the screen on dry ground
  // The sharpness that would take ms. About a fifth of a full picture does not go by the number of points: measured, between none in the air and a quarter at night.
  float fits(float ms) const;




  void pace();





















  // What each step of the picture costs the card, for "pace" in linux/play.inc.
  bool prof = false;
  std::vector<std::pair<const char *, GLuint>> stamps;
  std::map<std::string, std::pair<double, int>> spent;
  void stamp(const char *name);






  double tris[FM_N] = {};  // drawn in the main view while prof is set
  mutable long bodyCalls = 0;  // the moving mesh of people, including shadows and reflections
  double spend(std::vector<std::pair<const char *, GLuint>> &stamps);













  void render(const View &v, vec3 focus, GLuint outFb, int outW, int outH);




































































































































































































































































































































































































































































































































































































































  vec3 bal{1, 1, 1};  // colour balance by day; the golden light of New York is not everywhere
  vec3 roofAt{1e9f, 0, 0};
  int roofVer = -1;
  Target openT[2];  // how much sky each place sees, see FS_OPEN: the one in use and the next
  vec3 openAt{1e9f, 0, 0}, openTo{1e9f, 0, 0};
  int openVer = -1, openNow = -1, openUse = -1;
  bool openDue = false;
  float openT0 = -9;
};
extern  Renderer R;
