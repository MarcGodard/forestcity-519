#pragma once
// ---- bullet holes ------------------------------------------------------------
// The newest N shots that struck something hard. A solid is only the rough shape of a wall and says nothing of glass, so the triangles that are drawn are asked:
// a worker makes them once more for the tile or the kind of car that was hit, and the hole appears when they are there, usually before the smoke is gone.
// Like tyre marks they carry their time, so a replay of the past shows those of its moment.
struct BulletHole {
  vec3 p, n;            // on the drawn surface, and the way out of it; on a car in body axes, undamaged
  vec3 tri[3];          // cars: the triangle it lies in, which bends with the body
  float b1 = 0, b2 = 0;
  float t = 0, gone = 1e9f;  // struck, and no longer there: repaired, or its post knocked over
  float size = 1, turn = 0;
  float deep = 0, edge[4] = {};  // M_FACADE paints its panes behind the wall: how far, and from the hole to the frame left, right, below, above
  vec3 post;            // foot of the prop it is in
  uint32_t gen = 0;     // of the car
  int16_t kind = 0, host = -1, pane = -1;  // host: the VehPart it moves with; pane: the glass it is in
  int house = -1, tile = -1;
  uint8_t look = 0, seed = 0;
  bool car = false, prop = false, wait = false;  // wait: its house was struck, and nobody has looked yet whether this piece of wall still stands
};
struct Holes {
  enum { STONE, BRICK, METAL, WOOD, GLASS, SHEET, LOOKS };  // SHEET: painted, of a car
  static const int N = 400, VARS = 3;
  static constexpr float SEEN = 45, CRACK = .16f;  // CRACK: how far the cracks in glass reach
  std::vector<BulletHole> all;
  long made = 0;
  Rng r{77};
  GpuMesh art[LOOKS][VARS];

  // ---- what is drawn, for rays ----
  struct Skin {
    struct Piece {
      Cooked c;
      int host = -1, pane = -1;
    };
    std::vector<Piece> piece;
    std::atomic<bool> ready{false};
    long used = 0;
  };
  typedef std::shared_ptr<Skin> SkinP;
  std::map<int, SkinP> tiles, bodies, props;
  long clock = 0;
  static void keep(std::map<int, SkinP> &m, size_t most);








  SkinP tileSkin(int id);

















  SkinP bodySkin(int kind);































  SkinP propSkin(int kind);












  struct Touch {
    float t = 1e9f, b1 = 0, b2 = 0;
    vec3 n;
    const Skin::Piece *piece = nullptr;
    uint32_t i = 0;  // its first corner in piece->c.i
    const GVtx &at(int k) const;
    int mat() const;
    vec2 uv() const;
  };
  static vec3 normal(const GVtx &g);



  // The nearest triangle between a and b metres along the ray that shows its face. out: parts and panes a car has lost.
  static Touch cast(const Skin &s, vec3 o, vec3 d, float a, float b, uint32_t out = 0);






































  // ---- what a surface does when it is struck: a look, or -1 for nothing that stays ----
  static int lookOf(const Touch &w, int surf);
























  // The opening of a window that the shader paints into a wall: M_FACADE of renderer.h, the same numbers. True when the bullet went in there; edge as in BulletHole.
  static bool window(const Touch &w, vec3 d, float &deep, float *edge, vec3 &shift);












  // How large it may be here, as a share of reach: all round it there has to be the same surface, or it would stick out over an edge.
  static float room(const Skin &s, vec3 p, vec3 n, int look, int surf, float reach, float slack, uint32_t out);















  // ---- shots ----
  struct Shot {
    vec3 o, d;  // on a car in its body axes
    float t, when, age = 0;
    int tile = -1, surf = 0, house = -1, kind = -1;
    uint32_t gen = 0;
    bool prop = false;
    Prop q;
  };
  std::vector<Shot> todo;
  void add(const Shot &s);



  static int tileOf(int sol, vec3 at);




  void wall(vec3 o, vec3 d, float t, int sol);














  void body(const Vehicle &c, vec3 o, vec3 d, float t);





  static bool holds(const Vehicle &c);
  void put(BulletHole h);




  void landed(const Shot &s, const Skin &k);

































































  // ---- what takes them away ----
  void healed(uint32_t gen, float before = 1e9f);



  void fell(vec3 post);



  void crumbled(const Prop &q);




  void struck(int house);



  void tidied(uint32_t but);



  void clear();
  std::vector<int> again;  // tiles whose walls have changed
  void recheck();


























  // ---- the picture ----
  void shape();























































































  void one(const BulletHole &h, vec3 p, vec3 n, float L, float size);
















  std::vector<const BulletHole *> onCars;  // of this picture
  void draw(const View &v);




































  // As bend() in the vertex shader: where a point of the undamaged body has gone, folds of the metal and all.
  static vec3 bent(const VehSpec &s, const vec3 *d, vec3 p);





















  // Those of one car, called while it is drawn. place: where a part of it is, hanging or swung open.
  template <class F>
  void car(const VehS &o, const vec3 *dent, vec3 eye, F &&place) {
    for (const BulletHole *q : onCars) {
      const BulletHole &h = *q;
      if (h.gen != o.gen || h.kind != o.kind || (h.host >= 0 && o.broken >> h.host & 1) || (h.pane >= 0 && o.broken >> h.pane & 1)) continue;
      vec3 p = h.p, n = h.n;
      if (dent) {
        const VehSpec &s = VEH[o.kind];
        const vec3 a = bent(s, dent, h.tri[0]), b = bent(s, dent, h.tri[1]), c = bent(s, dent, h.tri[2]);
        p = a * (1 - h.b1 - h.b2) + b * h.b1 + c * h.b2;
        const vec3 m = cross(b - a, c - a), was = cross(h.tri[1] - h.tri[0], h.tri[2] - h.tri[0]);
        if (len(m) > 1e-9f) n = norm(m) * (dot(was, h.n) < 0 ? -1.f : 1.f);
      }
      const mat4 X = place(h.host);
      p = xform(X, p), n = norm(xdir(X, n));
      if (const float L = len(p - eye); L < SEEN && (h.look == GLASS || dot(eye - p, n) > 0)) one(h, p, n, L, h.size);
    }
  }
  void tell() const;











};
extern  Holes holes;
