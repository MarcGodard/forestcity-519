#pragma once
// ============================================================================
//  7a'. CUSTOM PARTS
//     The rims a custom shop bolts on, made when a car first shows them and
//     then shared by all, by make, size and tyre. And rows(): how the numbers
//     of one Custom become what coat() in the scene shader reads.
//     Makes and names of rims are invented.
// ============================================================================

struct KitArt {
  static constexpr int RIM_N = 11;
  static const char *rimName(int i);




  // Heights and places of a body that paint goes by, in its own metres.
  struct Frame {
    bool on = false;
    vec4 S, X, E;
  };
  static const Frame &frame(int k);












  static bool takes(int k);






  static vec3 lin(vec3 c);



  // col: its paint as it is drawn, dust included. burnt: 0 to 1. Returns the w for the colour, see Renderer::kitRow.
  static float rows(const Custom &c, int k, vec3 col, float burnt);




























  // ---- wheels ----
  static constexpr float ZRIM = 1 / 15.f, ZCAL = 2 / 15.f;  // which part a painted face is, for coat()
  static void rim(Mesh &o, float R_, float W, int st, float rr, int wall, bool cal, int lod);














































































































































































  static void caliper(Mesh &o, float rr, float W);











  struct Wheel {
    GpuMesh lod[3], cal;
  };
  static float share(int kind, int size);


  static int inches(int kind, int size);
  static const Wheel &wheel(int kind, const Custom &c);


















};
