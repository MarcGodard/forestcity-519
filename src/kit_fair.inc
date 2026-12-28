// Part of struct Kit, included by world_kit.h.
  // ---- the Western Fair: ten days from the Friday after Labour Day, on the big lot between Florence and Rectory Street where the real midway stands. What is there is only felt here, sunk out
  //      of the world for the rest of the year (World::fair); what is seen, and all that happens, is in fair.h. Layout, stalls and what is sold are made up ----
  static constexpr int FAIR = -8;  // Solid::house of what is there then, beside Waters::ICE
  static constexpr float FAIR_X = 2398, FAIR_Z = -612, FAIR_R = 78;
  static bool fairTown();
  static bool fairDay(int day);






  static bool fairDay();
  static bool fairOpen();
  static bool fairGround(vec2 p);
  // The ground plan: a along the midway from the gate to the wheel, b across it.
  static vec2 fairAt(float a, float b);
  static float fairYaw();
  enum { FS_STRIKER, FS_BOTTLES, FS_DUCKS, FS_CORN, FS_TART, FS_LEMON, FS_N };
  struct FairStall {
    float a, b;
    const char *name;
    unsigned col;
    bool game;
  };
  static const FairStall &fairStall(int i);




  static float fairFace(int i);
  static constexpr float WHEEL_A = 35, WHEEL_R = 11, WHEEL_H = 13;
   static vec4 tFair[FS_N + 1];
  static void paintFair();











  void fairSolids();














