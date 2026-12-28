#pragma once
// ============================================================================
//  6a. BODIES
//     People as meshes: parts of bodies, clothes, shoes and hair in one standing
//     pose, mixed from shapes (sex, build, age, some forty of the face), dressed
//     and bent to the 23 joints of a Skel. Made by tools/people (sources and
//     licences: README). The body under the clothes is not in the file.
// ============================================================================
#include "people_data.inc"
struct BodyKit {
  enum { L = 4 };
  enum Kind { K_SKIN = 1, K_EYES, K_TEETH, K_CLOTH, K_SHOE, K_HAIR };
  struct Delta {
    int id;
    float s;
    std::vector<int8_t> d;  // x of all corners, then y, then z
  };
  struct Part {
    std::string name;
    int kind = 0, tex = 255;
    bool two = false;
    float metre = 1;  // how much cloth one side of its map covers
    std::vector<vec3> p;
    std::vector<uint16_t> pi, idx[L];
    std::vector<vec2> uv;
    std::vector<uint8_t> bone, w, ao, zone;  // four of bone and w each
    std::vector<Delta> d;
    int nv[L], np[L];  // the corners a level needs are the first ones
  };
  struct Map {
    std::string name;
    int s, ch;
    float metre = 0;  // for maps that belong to the part of another
    std::vector<uint8_t> px;  // RGBA
  };
  enum Shape {
    S_FEM, S_HEAVY, S_THIN, S_MUSC, S_OLD, S_ASIAN, S_AFRICAN, S_FAT, S_OVAL, S_ROUND, S_SQUARE, S_TRIANG, S_WIDE, S_TALL, S_BROW, S_TEMPLE, S_BROWANG, S_BROWUP, S_EYESIZE, S_EYEGAP, S_EYETILT, S_EYEFOLD, S_EYEBAG, S_EYEDEEP, S_NOSEWIDE, S_NOSELONG, S_NOSEOUT,
    S_NOSEHUMP, S_NOSETIP, S_NOSTRIL, S_MOUTHWIDE, S_LIPUP, S_LIPLOW, S_MOUTHUP, S_LAUGH, S_CHEEKBONE, S_CHEEK, S_CHINWIDE, S_CHINTALL, S_CHINOUT, S_JAW, S_EARSIZE, S_EAROUT, S_DBLCHIN, S_NECKWIDE, S_MOUTHANG, S_BROWSOFT, S_SMILES, S_BLINK, S_OPEN, S_SMILE, S_PURSE, S_BROWMOVE, S_GRIP, S_HOLD, S_N
  };
  enum Bone { B_PELVIS, B_SPINE, B_CHEST, B_NECK, B_HEAD, B_CLAV, B_UARM, B_UARM2, B_FARM, B_FARM2, B_HAND, B_THIGH = B_CLAV + 12, B_THIGH2, B_SHIN, B_FOOT, B_JAW = B_THIGH + 8, B_N };
  std::vector<Part> part;
  std::vector<Map> map;
  bool on = false;
  int find(const char *n) const;




  int layer(const char *n) const;




  bool read(const std::vector<uint8_t> &r);




































































































































































  // The simulated T-shirts bunch into spikes under the arms even at rest.
  // Ease those folds once, across the UV seam, before fitting the shirt.
  static void sleeves(Part &q);



















  // The drape left the hem of the coats in points: its line is drawn smooth, and the rows above it follow.
  template <class F>
  static void level(Part &q, const std::vector<char> &trunk, const F &root) {
    std::map<std::pair<int, int>, int> edge;
    const auto &I = q.idx[0];
    for (size_t t = 0; t < I.size(); t += 3)
      for (int e = 0; e < 3; e++) {
        const int a = q.pi[I[t + e]], b = q.pi[I[t + (e + 1) % 3]];
        edge[{std::min(a, b), std::max(a, b)}]++;
      }
    float lowest = 9;
    for (const auto &e : edge)
      if (e.second == 1) lowest = std::min(lowest, std::min(q.p[e.first.first].y, q.p[e.first.second].y));
    std::map<int, std::vector<int>> next;
    for (const auto &e : edge)
      if (const int a = e.first.first, b = e.first.second; e.second == 1 && q.p[a].y < lowest + .14f && q.p[b].y < lowest + .14f && trunk[root(a)] && trunk[root(b)]) next[a].push_back(b), next[b].push_back(a);
    std::map<int, vec3> now, was;
    for (const auto &v : next) now[v.first] = q.p[v.first];
    const auto pass = [&](float k) {
      was = now;
      for (const auto &v : next)
        if (v.second.size() == 2) now[v.first] = lerp(was[v.first], (was[v.second[0]] + was[v.second[1]]) * .5f, k);
    };
    for (int i = 0; i < 24; i++) pass(.5f), pass(-.52f);  // points go, the girth stays
    std::map<int, vec3> flat_ = now;
    for (int i = 0; i < 160; i++) pass(.5f);
    std::vector<vec3> d(q.p.size(), vec3{0, 0, 0});
    std::vector<char> set(q.p.size(), 0);
    for (const auto &v : now) d[v.first] = vec3{flat_[v.first].x, v.second.y, flat_[v.first].z} - q.p[v.first], set[v.first] = 1;
    for (int ring = 0; ring < 5; ring++) {
      std::map<int, std::pair<vec3, int>> add;
      for (const auto &e : edge)
        for (int s = 0; s < 2; s++)
          if (const int a = s ? e.first.second : e.first.first, b = s ? e.first.first : e.first.second; set[a] && !set[b]) {
            auto &x = add[b];
            if (!x.second) x.first = {0, 0, 0};
            x.first += d[a], x.second++;
          }
      for (const auto &x : add) d[x.first] = x.second.first * (.78f / x.second.second), set[x.first] = 1;
    }
    for (size_t i = 0; i < q.p.size(); i++) q.p[i] += d[i];
  }
  // Coats only. Below the armpits the trunk hangs together without its sleeves, whose own hems are left alone.
  static void hemmed(Part &q);















  void load();


















  // ---- bones: a frame for each from the joints. The rule is that of tools/people/rig.py, by which the parts were put into their pose
  typedef mat4 M;
  static M fr(vec3 x, vec3 y, vec3 z, vec3 p);




  static M yz(vec3 y, vec3 z, vec3 p);



  static void frames(const Skel &s, M *F);


































  // The pose the parts are in.
  static Skel stand(bool fem);


















  static M inv(const M &a);







  // From the parts as they lie in the file to this skeleton. grown: his size; along each limb he is as long as the skeleton says.
  static void bones(const Skel &s, bool fem, float grown, M *out);

































};
extern  BodyKit bodyKit;

// Somebody dressed: his parts mixed and coloured once, then only bent every frame.
struct Figure {
  struct Wear {
    int part;
    vec3 col;
    uint8_t a = 0, b = 0, k = 0;  // for FS_SCENE, see person() there
    int from = 0, to = 255;       // which zones of it show
    float puff = 0;               // out along the normal
    float cut = 0;                // nothing below this height: trousers become shorts
    float lo = -1, hi = 9;        // skin only between these heights: the rest is under shoes and skirt, and would come through where they bend
    float tuck = 0;               // from this height up it is pulled in, under what hangs over it
    int shade = -1;               // of the head: how thick hair stands on it, else the zone goes to the shader
    bool in = false;              // of the head: the chest keeps clear of a closed top
    bool over = false;            // worn over a coat: puff moves it away from the trunk as it is, a strap must not swell
    bool under = false;           // drawn with something else worn under it, in
    vec3 col2, col3;              // these colours: zones 128 and 129
    int onto = -1;                // lies on this one of wear, whatever build and folds do to it, and moves along
    float hangs = 0;              // hangs loose round the thighs, this far off them: a bent knee pushes it out
    uint8_t bands = 0;            // of a fire fighter's suit: 1 coat, 2 trousers
  };
  struct Level {
    Skinning::Ref gpu;
    std::vector<vec3> p, n;
    std::vector<uint8_t> bone, w;
    std::vector<uint32_t> pi, i;
    std::vector<Vtx> v;
    struct Loose { uint32_t p, i, j; float off; };  // corner that hangs round the thighs; or, off 0: cloth from p on, corners i to j of the triangles
    std::vector<Loose> loose, cloth;
    struct Face { int id; std::vector<std::pair<uint32_t, vec3>> d; };
    std::vector<Face> face;
    int eye[2] = {}, teeth[2] = {};  // corners of the eyes, for where they look; places of the teeth, which are there only while the mouth is open
    bool ready = false;
    long used = 0;
    size_t bytes() const;
  } l[BodyKit::L];
  std::vector<Wear> wear;
  float mix[BodyKit::S_N] = {};
  bool fem = false, under = false;  // under: a hat
  int back = -1;                    // a cap worn the other way round: which of wear
  float grown = 1;
  uint64_t key = 0;
  long used = 0;
  // Where a line that runs level from front (side 1) or back (-1) meets a garment: how far out, and the corner next to it.
  struct Laid { const BodyKit::Part *P; const vec3 *p; int q; };
  static bool meets(const Laid &g, float y, float z, float side, float &x, int &near);
















  // Bands and letters that shine back are cut out of the cloth and laid a little over it, so that they bend with it.
  static void shine(Level &o, const BodyKit::Part &P, int q, uint32_t p0, int kind);

























































































  void make(int q);





















































































































  static Skinning::Ref upload(const Level &o);













































  void draw(MB &m, Skel s, int q, const float *now, int hid = 0);




































































































};
