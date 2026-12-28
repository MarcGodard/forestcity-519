#pragma once
// ============================================================================
//  WINDSHIELDS
//     Rain and snow on the glass of vehicles close by, and the wipers that
//     take it off. The drops have no memory: each place of the glass has a
//     drop that comes and goes by the clock, and shows only if it came after
//     the blade was last there, which follows from the angle of the blade.
//     The shape of each screen is that of its body, see CarBuild::shield.
//     In dry weather nothing of this runs but wipers that lie still.
// ============================================================================
struct Shield { // the windshield of one kind of vehicle, in body axes
  enum { NU = 17, NV = 7 };
  struct Blade {
    float z, s, R, r0, a0, a1,
        way; // where it turns, across the glass and up it; reach, where the
             // rubber begins; angles at rest and turned back; way: -1 mirrored
  } b[2];
  int blades = 0;
  bool level = false; // two arms keep the blade upright, as on city buses. r0
                      // is then half its length
  vec3 g[NU][NV];     // b from -1 to 1, h from the cowl to the roof
  vec3 o, up, n;
  float S = 0, W = 0;
  template <class F> void set(F f) {
    for (int i = 0; i < NU; i++)
      for (int j = 0; j < NV; j++)
        g[i][j] = f(i * 2.f / (NU - 1) - 1, (float)j / (NV - 1));
  }
  vec3 on(float u, float h) const;

  float high(vec3 p) const;
  float wide(float h) const;
  // The point of the glass z to the right and s up it, lifted off by so much.
  vec3 at(float z, float s, float lift = 0) const;

  void move(float x);

  void finish(vec3 k);

  // Arms and blades, k of the way up. put: from body axes to where it is to be
  // drawn.
  template <class F> void wipers(MB &m, float k, F put) const {
    for (int i = 0; i < blades; i++) {
      const Blade &q = b[i];
      const float a = lerp(q.a0, q.a1, k);
      const auto P = [&](float r, float lift) {
        return put(at(q.z + q.way * r * cosf(a), q.s + r * sinf(a), lift));
      };
      const vec3 hub = put(at(q.z, q.s, .02f));
      m.st = {vec3{.055f, .057f, .06f}, M_PLAIN, .6f};
      m.cyl(put(at(q.z, q.s, -.02f)), put(at(q.z, q.s, .035f)),
            level ? .028f : .016f, level ? .024f : .013f, 8);
      if (level) {
        const vec3 c = P(q.R, .05f);
        m.cyl(put(at(q.z, q.s, .05f)), c, .012f, .009f, 6);
        m.cyl(put(at(q.z - q.way * .04f, q.s, .042f)),
              put(at(q.z + q.way * (q.R * cosf(a) - .04f), q.s + q.R * sinf(a),
                     .042f)),
              .007f, .007f, 6);
        vec3 was;
        for (int e = 0; e <= 4; e++) {
          const vec3 p =
              put(at(q.z + q.way * q.R * cosf(a),
                     q.s + q.R * sinf(a) + q.r0 * (e * .5f - 1), .014f));
          if (e)
            m.cyl(was, p, .009f, .009f, 5);
          was = p;
        }
        continue;
      }
      const float mid = (q.r0 + q.R) * .5f;
      m.cyl(hub, P(mid * .55f, .042f), .009f, .008f, 6),
          m.cyl(P(mid * .55f, .042f), P(mid, .024f), .008f, .005f, 6);
      vec3 was;
      for (int e = 0; e <= 6; e++) {
        const vec3 p = P(lerp(q.r0, q.R, e / 6.f), .009f);
        if (e)
          m.cyl(was, p, .0065f, .0065f, 5);
        was = p;
      }
    }
  }
};

struct Windshields {
  // A wiper motor: once up and down in T, then it rests until P has gone by.
  // Every vehicle listens to one of them.
  struct Motor {
    float u = 1e4f, T = 1.3f, P = 1.3f;
    bool lies() const;
    float up() const;
    void step(float dt, float rain);
  };
  enum { OWN = 8 };
  Motor motor[OWN + 1];
  float wet = 0, cap = 0, run = 0,
        flow =
            0; // of his own glass: how much falls on it, snow that stays where
               // no blade comes, metres the drops have run and how fast
  float salt = 0; // film of road salt in winter, but where the blades go
  float allWet = 0, allCap = 0, last = -1, dryT = 1e3f; // of everybody's
  struct Pane {
    const GpuMesh *m;
    mat4 x;
    int row, motor;
    bool mine;
    const Shield *s;
  };
  std::vector<Pane> list;
  Mesh arms;
  GpuMesh armsG;
  vec3 from; // arms are kept near here
  Prog p;

  int swept = 0; // for the ears: 1 his blades have just set off, 2 they come
                 // back, + 4 over glass that is almost dry
  bool any() const;
  bool moves(int m) const;
  // Once a picture. covered: something keeps the rain off his vehicle; v: how
  // fast that goes ahead, m/s.
  void step(float now, bool covered, float v, vec3 eye);

  void init();
  void draw(const mat4 &from_, vec3 eye, float w, float h);
};
extern Windshields shields;

// Where raindrops burst about the eye: height of the ground by squares of half
// a metre, a few hundred of them a picture as he moves. None on water below its
// surface, none in grass.
struct Wet {
  enum { N = 64 };
  static void chart(vec3 eye);
};

extern const char *FS_SHIELD;
