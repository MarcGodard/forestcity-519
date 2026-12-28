#pragma once
// ---- Engine 86 beside Dundas Street: whoever touches it hears the bell, and a shell wakes it up ----
struct Old86 {
  bool rung = false;
  double woke = -1e9;  // when something last blew up on it
  float puff = 0, toll = 0;
  void step(float dt);































};
extern  Old86 old86;
