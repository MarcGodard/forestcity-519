  // ---- a repair garage one can drive into: things of type "garage" in a city's file. m: middle of the front at its foot, face: out of it. The whole house stands here, its outline is "gone" from the map ----
  // w d eave rise     the front house: width, depth, height of its walls and of the steep roof on them, the ridge along the front
  // front             the front from left to right, "wall:1.8,bay:3.1,win:4.9": metres of wall, garage door, glass with a door in it. doorh: height of the garage doors
  // back              the flat house behind: from:to along the front, depth, height, middle and width of the garage door in its right wall
  // board             the sign, lines apart by "|". pole: across:out of a sign on posts. flags, tubs: across:out,... (tubs with a colour)
  // pad               asphalt, across:out of its corners. rows: of parking lines, across:out of the first, how many, 1 when they stand sideways
  // wall roofcol trim ink    colours
  // map open days busy       see garages(): what src/garage.h needs
  // "across" runs to the right as one looks at the front, 0 in the middle; "out" towards who looks.
  struct Garage {
    struct Bay {
      vec3 mid;  // of the doorway on the ground, in the frame X
      float yaw, w, h, deep;  // the way out, in the world; size of the opening; room behind it
      bool lift = false;      // a car stands in it
    };
    const TownLook *k;
    mat4 X;  // x: out, z: to the left of who looks at it, y 0 on the ground
    vec3 p;
    float yaw;
    std::vector<Bay> bay;
    int from = 8, to = 18, days = 62;  // opening hours; one bit a day, 1 is Sunday
    vec3 at(vec3 q) const;
  };
  static const std::vector<Garage> &garages();




























  static bool honest(vec3 p);




  void townGarage(const mat4 &X, const TownLook &k, bool fine);






























































































































































































  static constexpr float LIFT = .95f;  // how high a car stands on the lift
