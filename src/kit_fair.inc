// Part of struct Kit, included by world_kit.h.
  // ---- the Western Fair: ten days from the Friday after Labour Day, on the big lot between Florence and Rectory Street where the real midway stands. What is there is only felt here, sunk out
  //      of the world for the rest of the year (World::fair); what is seen, and all that happens, is in fair.h. Layout, stalls and what is sold are made up ----
  static constexpr int FAIR = -8;  // Solid::house of what is there then, beside Waters::ICE
  static constexpr float FAIR_X = 2398, FAIR_Z = -612, FAIR_R = 78;
  static bool fairTown() { return Parts::fair && gTown.on && gTown.file == "london-on"; }
  static bool fairDay(int day) {
    int y, m, d;
    Env::dateOf(day, y, m, d);
    if (m != 9) return false;
    const int labour = 1 + (8 - Env::weekday(Env::dayOf(y, 9, 1))) % 7;
    return d >= labour + 4 && d <= labour + 13;
  }
  static bool fairDay() { return fairTown() && fairDay(gEnv.day); }
  static bool fairOpen() { return fairDay() && gEnv.hour >= 11 && gEnv.hour < 23; }
  static bool fairGround(vec2 p) { return fairTown() && len(p - vec2{FAIR_X, FAIR_Z}) < FAIR_R; }
  // The ground plan: a along the midway from the gate to the wheel, b across it.
  static vec2 fairAt(float a, float b) { return {FAIR_X + a * .94f + b * .342f, FAIR_Z - a * .342f + b * .94f}; }
  static float fairYaw() { return atan2f(-.342f, .94f); }
  enum { FS_STRIKER, FS_BOTTLES, FS_DUCKS, FS_CORN, FS_TART, FS_LEMON, FS_N };
  struct FairStall {
    float a, b;
    const char *name;
    unsigned col;
    bool game;
  };
  static const FairStall &fairStall(int i) {
    static const FairStall S[FS_N] = {{-27, -9.5f, "HIGH STRIKER", 0xc02a2a, true},  {-11, -9.5f, "KNOCK 'EM DOWN", 0x2a5aa8, true}, {5, -9.5f, "LUCKY DUCKS", 0x2a8a4a, true},
                                      {-27, 9.5f, "CORN DOGS", 0xd89020, false}, {-11, 9.5f, "DEEP FRIED TARTS", 0xb03a78, false}, {5, 9.5f, "LEMONADE", 0xe0b820, false}};
    return S[i];
  }
  static float fairFace(int i) { return fairYaw() + (fairStall(i).b < 0 ? PI / 2 : -PI / 2); }
  static constexpr float WHEEL_A = 35, WHEEL_R = 11, WHEEL_H = 13;
  inline static vec4 tFair[FS_N + 1];
  static void paintFair() {
    if (!fairTown()) return;
    for (int i = 0; i < FS_N; i++)
      tFair[i] = gAtlas.add(640, 110, [i](Paint &p) {
        p.all(fairStall(i).col);
        p.text(fairStall(i).name, F_ROCK, 78, 320, 56, 0xfff4d8, 610);
      });
    tFair[FS_N] = gAtlas.add(1000, 130, [](Paint &p) {
      p.all(0x7a1c24);
      p.text("WESTERN FAIR", F_ROCK, 104, 500, 66, 0xffe9a8, 960);
    });
  }
  void fairSolids() {
    const auto put = [&](vec2 q, float yaw, vec3 lo, vec3 hi, int surf, bool thin = false) {
      const mat4 X = mAt({q.x, gTown.lift(q.x, q.y) + CURB, q.y}, yaw);
      sol[solidIn(X, lo, hi, surf, thin)].house = FAIR;
    };
    for (int i = 0; i < FS_N; i++) {
      const FairStall &s = fairStall(i);
      if (i == FS_STRIKER) put(fairAt(s.a, s.b), fairFace(i), {-1.2f, -1, -.5f}, {-.4f, 5.6f, .5f}, SF_WOOD);
      else put(fairAt(s.a, s.b), fairFace(i), {-1.5f, -1, -2.3f}, {1.35f, 3.1f, 2.3f}, SF_WOOD);
    }
    for (float u : {-2.4f, 2.4f})
      for (float v : {-6.2f, 6.2f}) put(fairAt(WHEEL_A + u, v), fairYaw(), {-.35f, -1, -.35f}, {.35f, 4, .35f}, SF_METAL);
    put(fairAt(WHEEL_A, 0), fairYaw(), {-1.6f, -1, -9.5f}, {1.6f, .45f, 9.5f}, SF_METAL);  // the platform under it
    for (float v : {-5.4f, 5.4f}) put(fairAt(-43, v), fairYaw(), {-.3f, -1, -.3f}, {.3f, 5, .3f}, SF_WOOD);
  }
