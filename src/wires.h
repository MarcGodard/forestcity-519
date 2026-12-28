#pragma once
// ---- wires that came down ------------------------------------------------------
// A pole that is knocked over lets go of its wires. They hang on from the next pole or from the house, fall across the street and lie there; the bare ones at the top
// spark while the breaker of the line tries again, three times as a real one does, and are dead after that.
// The standing ones are part of World::Tile::wood[16], out of which each that falls is wiped. How one falls depends on its beginning alone, so that a replay,
// which goes back in time, shows it whole and then falling the same way.
struct Wires {
  static constexpr float STEP = 1 / 60.f, REST = 11, NEVER = 1e9f;  // REST: seconds until it is still
  static constexpr int MOST = 220;
  struct Rope {
    Kit::Cable l;
    Tile *t;
    int at, made;            // which line of the tile, and of which making of that tile
    float loose[2] = {NEVER, NEVER};  // since when each end has been off its pole
    float now = 0, until = 0, seg = 0;
    int n = 0;               // steps
    std::vector<vec3> p, o;  // now, and a step before
    std::vector<float> g;    // the ground below
    std::vector<GVtx> was;   // its corners in the mesh of the tile
    std::vector<std::pair<int, vec3>> on;  // cars it lies on
    bool lies = false, dead = false;  // dead: there were too many, it is no longer drawn, but its place in the tile stays empty
    float start() const;
    uint32_t dice(int k) const;



    float die(int k) const;
  };
  std::vector<Rope> all;
  int seen = -1;
  GpuMesh still, moving;
  bool stir = true;  // still has to be made again

  // When the breaker has closed: from the fall on.
  static bool live(float age);

  // ---- which ones are down ----
  static float gone(vec2 p);




  static void write(const Rope &r, const std::vector<GVtx> &v);




  void sync();






































  // ---- how one falls ----
  static void hang(Rope &r);













  // As it lies when it came down long ago, without all the steps to there: from the end that still hangs straight down, and on along the ground.
  static void lay(Rope &r);
















  static void step(Rope &r);











































  // Over the roofs of the cars that stand under it, instead of through them.
  static void cover(Rope &r);




















  static void run(Rope &r, float t);













  void advance();














  // ---- fire and noise, once a tick ----
  void spark(float dt);



















  // ---- the picture ----
  static void put(MB &m, const Rope &r);











  void draw();














};
extern  Wires wires;
