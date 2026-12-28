  // ---- the roadside of a city pack as one knows it from driving: signs over the 401, high masts, noise walls, road works on Wellington, the signal bridge on
  // Dundas, big stores and halls of other faiths. Hooks: townTile, townFences, townBlock, townKnown. Heights here are of the world, not above the ground. ----
  static bool clearOfRoads(vec2 q, float room);










  static bool clearOfHouses(vec2 q, float room);


  static bool named(const TownRoad &r, const char *s);
  static bool hereIn(const TownTile &t, vec3 q);

  // ---- signs over the road ----
  // A line of a board: "~" before it for a small one, "#402 " for that shield before it, a tab before what stands at the right end.
  struct RoadBoard {
    const char *tab;      // number of the exit
    int shield;           // of the highway it leads to; below 0 of a county road; 1 is the H of a hospital
    const char *line[5];
    char arrow;           // r: up and to the right, u: straight on, 1 to 3: that many down, onto lanes
    bool foot;            // an arrow on yellow
  };
  struct RoadSign {
    float x, z, back;  // the fork it speaks of, and how far before it, along the road
    char kind;         // c: an arm from the right, s: across this side, b: across both, g: on posts beside the road
    std::vector<RoadBoard> on, other;  // other: for those who come the other way, kind b
  };
  static const std::vector<RoadSign> &roadSigns();




































  struct RoadFrame {  // where one of them stands
    vec3 p, d;        // on the middle of that side, and the way they drive there
    std::vector<float> post;  // to the right of p
    float hw, a, b;   // the beam, from a to b
    float left = 0;   // middle of the other side
    float wide = 0;   // kind g
    const RoadSign *s;
  };
  struct RoadGore {  // the number of an exit on a post where the ramp parts
    vec3 p, d;
    const char *no;
  };
  struct Roadside {
    std::vector<RoadFrame> frame;
    std::vector<RoadGore> gore;
    std::vector<vec3> mast;
  };
  static bool backAlong(int id, float back, vec3 &p, vec3 &d, int &on);



















  static float postAt(vec3 p, vec3 right, float from, float to, float room);








  static const Roadside &roadside();

















































































































  // Lattice beam between two points on the frame X, along z: h high and w deep, its underside at y.
  void latticeBeam(const mat4 &X, float z0, float z1, float y, float h, float w, Finish f, bool fine);

















  static void roadArrow(MB &m, float x, float y, float s, char way, unsigned ink);









  void roadShield(MB &m, float x, float y, float h, int no, bool fine);

















  // One board on a wall frame: its middle at x, its lower edge at y. Returns how wide it is.
  struct RoadLine {
    std::string l, r;
    int shield = 0;
    float h;
    float w() const;
  };
  static std::vector<RoadLine> boardLines(const RoadBoard &b);















  static vec2 boardSize(const RoadBoard &b);






  void roadBoard(MB &m, const RoadBoard &b, float x, float y, bool fine);


























































  void townFrames(const TownTile &t, bool fine);




































































  void townMasts(const TownTile &t, bool fine);
























  // ---- noise walls. The city has surveyed every fence; those that run unbroken along these four roads, with the back of a yard or a block behind them, are walls. ----
  struct NoiseWalls {
    struct Piece {
      vec2 a, b;
      int kind, seed;
    };
    std::vector<std::vector<Piece>> in;  // by tile
    std::set<std::array<int, 4>> has;    // the fences they stand in for
    static std::array<int, 4> key(vec2 a, vec2 b);
  };
  static bool before(const TownHouse &h, vec2 a, vec2 b, float far_);

















  static const NoiseWalls &noiseWalls();












































































































































  static bool walled(const TownTile::Fence &q);
  void townNoise(const TownTile &t, bool fine);













































  // ---- Wellington Road is dug up from 2026 to 2028. Drums stand where no lane runs: along the free strip at the kerb, else behind the kerb ----
  static void drum(MB &m);









  static bool dugUp(const TownRoad &r);
  void townWorks(const TownTile &t, const std::vector<int> &ids);
















































  bool newsUp = false;
  void worksSign(const mat4 &X);












  void worksBoard(const mat4 &X);









  // ---- the arm with lights over Dundas before the tracks at Hale: it stands on the north side, for those who drive into town ----
  struct SignalBridge {
    bool there = false;
    mat4 X;      // its foot; +x: to those who arrive, +z: over the road
    float A = 0; // how far it reaches
    static constexpr float Y = 5.9f;
    template <class F>
    void lamps(F &&fn) const {  // fn(middle, which way it looks, left or right of a pair)
      for (float s : {1.f, -1.f})
        for (float c : {A - .7f, A * .55f, A * .2f})
          for (float e : {-.4f, .4f}) fn(vec3{s * .42f, Y + .42f, c + e}, s, e > 0);
    }
  };
  static const SignalBridge &signalBridge();



















  static void bridgeLit(MB &b, vec3 cross, float t);








  void townSignalBridge(const TownTile &t, bool fine);



























  // ---- the walls of big boxes that nobody described and that have no shop on them: brick or tan with piers and a band, ribbed metal over a brick base, or cast slabs ----
  static void ribs(MB &m, float x0, float x1, float y0, float y1, float z = 0);





  static int boxKind(const TownHouse &h);



  static unsigned boxEdge(const TownHouse &h);



  void boxWall(MB &m, const TownHouse &h, const Lot &l, float w, float H, bool front, bool yard);































































  // ---- synagogues, mosques, temples and kingdom halls are mapped as places of worship like the churches, and look nothing like them ----
  static bool otherFaith(const TownHouse &h);






  void townPrayerHall(const TownHouse &o, bool fine);








































  void townRoadside(const TownTile &t, bool fine);





