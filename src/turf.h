#pragma once
// Lawns close by: real blades within some steps of the camera, over the painted grass of FS_SCENE, which takes over further out.
// Where grass is known by squares of a quarter of a metre, a few hundred of them asked a picture as he moves. A whole square metre of it is one patch, what is left along
// edges, trunks and slopes are small ones. The blades carry the material of the ground and stand on it, so they have its colours, its shade and its seasons.
#pragma once

struct Turf {
  static constexpr int N = 128, ASK = 500;  // squares each way, asked in one picture
  static constexpr float Q = .25f, FAR_ = 14, NEAR_ = 5;
  struct At {
    int a = 1 << 30, b = 0;
    float y = 0;
    uint8_t kind = 0, ok = 0;  // kind: 1 grass, 2 a road or a lot, 0 the rest or not known; ok: 1 blades stand here, 2 none: too near the edge, where a kerb lies on the grass
  };
  std::vector<At> at;
  GpuMesh whole[2], bit[2];  // close by, and further out with fewer and broader blades
  int turn = 0;
  float tall = 0;

  static void sow(Mesh &m, float half, int n, float wide, int seed);




















  void make();









  // Mown to 6 or 7 cm in summer, short in the cold half of the year.
  static float height();



  void draw(vec3 eye);














































































};
extern  Turf turf;
