#pragma once
// ============================================================================
//  11e. WHAT THE CARVINGS SAY
//     Whoever stops in front of one of the odd things of kit_odd.inc on foot
//     reads its line, at most once a minute each.
// ============================================================================
struct Carvings {
  std::vector<float> rest;  // seconds until each may speak again
  void step(float dt);














};
extern  Carvings carvings;
