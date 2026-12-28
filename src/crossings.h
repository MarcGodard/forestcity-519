#pragma once
// ---- where streets meet rails: how level, and how rough -------------------------
// The pack lifts tracks up to a metre over a few streets that dip under them in life; its streets do not dip, and what was left was a wall of earth across the road, one for
// every track. Those lie flat now. And each crossing has its own state, always the same one: newly laid, worn, or as bad as Richmond Street.
struct Crossings {
  struct Strip {
    vec3 p, d;  // the middle of a track where the road crosses it, and its direction
    float half, rough;
  };
  std::vector<Strip> strip;
  std::vector<std::vector<int>> in;  // by tile
  static float hash(int k);
  static void flatten();
































  void build();
































  const std::vector<int> *near(float x, float z) const;




  // How much higher than the road, in metres: rails and the outer planks stand up by up to 3 cm, rounded, and not the same under both wheels.
  float up(float x, float z) const;












  // How far from the middle p of a crossing the gate stands for those who come from the side s (1: from where f points), so that a train passes it and the first car clear, on tracks that
  // run askew as well. half: of the tracks along the road; hw: of the road.
  float gate(vec3 p, vec3 f, float half, float hw, float s) const;













  // And how far to the right of the middle: behind the kerb, which may lie further out than the pack says. 0: nowhere, another road runs there.
  static float post(vec3 p, vec3 f, float hw, float s, float off);






  // Is somebody at p who goes along dir about to step on the rails?
  bool brink(vec3 p, vec3 dir) const;









  // Did something that went from a to b pass over a track in between? The state of it, or 0. rails: over either rail of it.
  float passed(vec3 a, vec3 b, bool rails = false) const;













};
extern  Crossings gCross;
