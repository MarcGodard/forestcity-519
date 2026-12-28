#pragma once
// ============================================================================
//  A DOG OFF THE LEASH
//     For stories. Unlike the dogs of people out for a walk (street_life.h) it
//     goes where it wants: it walks along its nose and turns in a bow, trots
//     and gallops, sits, sniffs, looks at him and barks. Its feet stay where
//     they are put. Nothing ever hits it: it gets out of the way.
// ============================================================================
struct Stray {
  bool on = false;
  vec3 p, to;
  float yaw = 0, v = 0, pace = 0;  // pace: how fast it wants to go to `to`, 0: stays
  float ph = 0, gait = 0;          // of a cycle, 0..1; 0 walks, 1 trots, 2 gallops
  float brake = 2.2f;
  float sit = 0, sniff = 0, happy = 0, jaw = 0, tilt = 0;
  bool wantSit = false, wantSniff = false;
  float happyTo = 0;
  float headYaw = 0, headUp = 0, wagT = 0, lost = 0, stuck = 0;
  vec3 look;       // what it looks at
  bool eyes = false;
  int tick = 0;
  static constexpr float SIZE = .92f;  // about 50 cm at the shoulder

  void put(vec3 at, float y);



  void go(vec3 q, float v_, bool on_ = false);  // on_: only a point on its way, it does not slow down for it
  void stay(bool sits);
  bool there(float r = .8f) const;
  void bark(float vol = 1);
  static float stride(float g);  // metres a cycle

  void step(float dt);

















































  void draw(MB &b, const View &view) const;
































































































































};
