#pragma once
// ---- geese, squirrels and the park in December -----------------------------------
// The geese of the river parks and the black squirrels: small pools near the player that live in the bird slots of a Snap behind the pigeons, so a replay shows them. Whatever
// comes at them, they get away. The lights in Victoria Park hang on the trees that stand there.
#define WILD_SAYS(name, ...)                           \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  static Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};
WILD_SAYS(L_GOOSE, "They have the right of way. They have always had it.", "That goose has been on that lawn since April. I think he pays rent.", "Don't look him in the eye.",
    "Sorry, goose!", "You go around him. Everybody goes around him.")
WILD_SAYS(L_SQUIRREL, "The squirrels are black here. You get used to being watched.", "Ohio got its black squirrels from us. We never got a thank you card.")
WILD_SAYS(L_RAIL, "There it is.", "I'm not late. I'm on Richmond, and there's a train.", "Every time. Every single time.", "Count the cars. It helps.")
WILD_SAYS(L_FEAST, "First time I ever hoped for a train.", "Oh, look at the lights on it!", "Worth the cold.")
WILD_SAYS(L_LIGHTS, "They hung the lights in the park. I may have teared up a bit.", "Every year I say I will only stay five minutes.")
#undef WILD_SAYS

struct Wildlife {
  static constexpr int GEESE = 24, SQ = 14;
  static_assert(PIGEONS + GEESE + SQ == BIRD_N, "the birds of a Snap: pigeons, geese, squirrels");
  enum { GONE = -1, GROUND, AIR, CHARGE };  // of a goose; a squirrel: GROUND, or TRUNK
  enum { RUN = 1, TRUNK };
  struct Goose {
    vec3 p{0, -50, 0}, v, tgt;
    float yaw = 0, flap = 0, fly = 0, neck = 0, want = 0, t = 0, up = 0, low = 0;
    int st = GONE;
    bool nipped = false;
  } g[GEESE];  // neck: 1 down in the grass, 0 up, -1 stretched out and hissing. up: seconds until it takes off
  struct Squirrel {
    vec3 p{0, -50, 0}, tree, tgt;
    float rad = .2f, yaw = 0, run = 0, climb = 0, sit = 0, ang = 0, h = 0, t = 0, calm = 0;
    int st = GONE, prop = -1;
  } q[SQ];
  Rng r{9176};
  vec3 me, home, next, sqAt{1e6f, 0, 1e6f};
  float spd = 0, air = 0, turn = 0, stroll = 30, hissT = 0, honkT = 5, talkT = 20, honk = 0;
  int flock = 0, spot = -1;
  long tick = 0;

  // ---- geese ----
  struct Spot {
    float x, z;
    int from, to, n;
  };  // months, how many
  static const Spot *spots(int &n);





  static bool lawn(vec3 &p);







  // Somewhere near c with room for a flock, on a path if there is one: that is where they are in the way.
  vec3 meadow(vec3 c, float far);











  vec3 stand(vec3 c, float far);






  void settle();






















  void rise(vec3 from);













  // Something fast close by? The nearest vehicle that will be here within a moment.
  static bool chased(vec3 p, float add);







  void geese(float dt);
































































































































































  // Drawn at p on its feet, 0.9 m with the head up.
  static void goose(MB &b, const BirdS &s, int i, bool fine);
















































  // ---- squirrels ----
  static float rootOf(int kind);
  static bool park(vec3 p, float in = 0);







  void trees();
































  vec3 around(const Squirrel &s, float d);








  void squirrels(float dt);



































































  static void squirrel(MB &b, const BirdS &s, int i, bool fine);

































  // ---- the lights in Victoria Park: December and the first days of January, from dusk to 23:00 ----
  static bool festive();




  static const int KINDS = PR_TALL_END - PR_YARD + 4, HUES = 4;  // see kindOf()
  GpuMesh lamps[KINDS][HUES];
  bool hung[KINDS][HUES] = {};
  struct Lit {
    vec3 p;
    float yaw;
    int kind;
    mat4 X;
    float fell;
  };
  std::vector<Lit> lit;
  int litVer = -1;
  static int kindOf(int k);
  static unsigned hue(int h);



  template <class F>
  static void along(int kind, float step, F &&f) {  // f(place, on the trunk): round it, then out along its nine thickest limbs, for a tree of this kind
    const auto &bone = W.proto[kind <= PR_TALL_END - PR_YARD ? PR_YARD + kind : PR_TREE_A + kind - (PR_TALL_END - PR_YARD + 1)].bone;
    const float pitch = .30f;
    for (size_t b = 0, out = 0; b < bone.size() && out < 9; b++) {
      const auto &o = bone[b];
      float s = 0, next = b ? .2f : .55f;  // the trunk starts below the ground
      for (size_t i = 0; i + 1 < o.p.size(); i++) {
        const vec3 d = o.p[i + 1] - o.p[i], e = norm(d), u = norm(cross(e, vec3{0, .02f, 1})), w = cross(u, e);
        const float L = len(d);
        for (; next < s + L; ) {
          const float k = (next - s) / L, R = lerp(o.r[i], o.r[i + 1], k) + .035f, a = next / pitch * TAU;
          f(o.p[i] + d * k + (u * cosf(a) + w * sinf(a)) * R, !b);
          next += b ? step * 1.25f : step * pitch / sqrtf(TAU * R * TAU * R + pitch * pitch);
        }
        s += L;
      }
      out += b > 0;
    }
  }
  static unsigned second(int h, int kind);  // of the branches
  const GpuMesh *strings(int kind, int h);












  void lights(MB &b, vec3 eye);































  static int hueOf(const Lit &l);

  // ---- him, the rails and a train ----
  vec3 boardAt{1e6f, 0, 0};
  float told = 0;
  void board(float dt);











  void rails();















































  vec3 somebody(bool goose) const;











  void step(float dt);



















  void write(Snap &s) const;









  void draw(MB &b, const Snap &s, const View &v);











};
extern  Wildlife wild;
