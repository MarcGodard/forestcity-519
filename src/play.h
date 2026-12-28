#pragma once
// ============================================================================
//  PLAYGROUND SWINGS
//     The frames stand in the tiles (kit_play.inc); the seats hang here, where
//     they can move: a little in the wind, each in its own time. Nobody is on
//     them: this town has no children in harm's way.
// ============================================================================
struct Swings {
  struct Set {
    vec3 p;
    float yaw;
    int bays, bucket;
    unsigned id;
    int piece;  // of wreck.h
  };
  std::vector<Set> all;
  bool read = false;
  void find();









  void draw(MB &b, const Snap &s, const View &v);













};
extern  Swings swings;
