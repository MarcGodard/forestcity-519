#pragma once
// ============================================================================
//  5b. THE EDGE
//     What lies past the last tile of a city pack. The roads run on into empty
//     fields, the land comes apart square by square until only its lines are
//     left, and the lines stop. All of it follows from the place alone: nothing
//     is kept, nothing is told to other players, and whoever turns round sees
//     it become solid again. In the city none of this runs.
//     The land here is in Town (heights, for wheels and feet as well as for
//     the picture), the shader's half in GLSL_COMMON, in metres past the border:
//       170 .. 470  squares, trees and road lose their surface
//       200 .. 640  the sky goes over into the dark
//       560 .. 900  lines grow thin and leave off
//             900   the last line. Nobody drives over it
// ============================================================================
struct EdgeAt {
  static constexpr float GO0 = 170, GO1 = 470, END = 900, LAW = 14;  // LAW: nobody but the player and his guests goes further than this
  static constexpr float RISE = .35f, SIDE = 3.2f;                   // roads lie on a low bank out there; width of its slope
};

// ---- the lie of the land ----


















































































// Height at a corner of the ground's grid, which goes on past the border: what the border has there, evened out, and hills that grow with the distance.

















// How far the surface lies above lift() out there: the kerb's height of the city's lawns runs out, roads climb onto their bank.






















// ---- what is drawn and stood on ----
struct Edge {
  static constexpr float T = Town::T, SEE = 1000;
  struct Tree {
    vec3 p;
    float yaw, gone;
    int kind, prop;  // prop: which of its piece
  };
  struct Piece {
    int a, b;
    Tile t;
    std::vector<Tree> tree;
  };
  std::vector<std::unique_ptr<Piece>> piece;
  GpuMesh bulb;
  bool told = false;  // he has been here before
  bool there = false;  // at the last line: what he drove over on the way stands again when he comes back
  void restore(vec3 p = {1e6f, 0, 1e6f});












  static void mark(Mesh &m, size_t from, uint8_t k);


  // Fields go on as they are at the border, as if mirrored in it, and turn into plain lots.
  static vec3 colour(float x, float z);






  static void land(Kit &k, float X, float Z);








































  static void roads(Kit &k, float X, float Z);
















































  // A road that meets the border at a slant ends in the city short of it on one side: asphalt and shoulder over the grass in between.
  static void wedge(Kit &k, float X, float Z);





















  static std::vector<Tree> wood(Kit &k, int a, int b, float X, float Z);



























  void add(int a, int b);


























  // Keeps the land round p there, a piece to a picture. Costs nothing further than SEE from the border.
  void stream(vec3 p, bool all = false);
































  void draw(vec3 eye, vec3 fwd);








































  // Speed outwards that still lets him stop at the last line without a jolt.
  static void slow(vec3 p, vec3 &v, float last, float brake, float *left = nullptr);














  // Before the vehicles of this tick move.
  void step();






















};
extern  Edge edge;
// On foot: not over the last line, and officers not far out of the city. from: where he was
void holdEdge(vec3 &p, vec3 from, float last);






