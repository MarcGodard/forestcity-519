#pragma once
// ============================================================================
//  17b. KARMA
//     What the town thinks of him, -100..100, in a city pack only: New York's
//     story is about criminals. Bad deeds come in as events, good ones from
//     deeds.h and from honest work. Five steps, and he dresses the part.
// ============================================================================

// What he wears when he has bought nothing, by step: -2 punk, -1 rough, 0 as he came, 1 neat, 2 a man of business.
Look karmaLook(int step);


































struct Karma {
  static constexpr long BOX = 40;  // price of a box for the food bank
  bool box = false;                // he carries one
  float v = 0, lastD = 0, showT = 99;  // lastD, why, showT: the last deed, for the HUD
  const char *why = "";
  int step_ = 0, deeds = 0;  // deeds: good ones so far
  float restT[4] = {};
  int car = -1;  // the last one he sat in: getting back in is no theft, and losing it no crime
  uint32_t gen = 0;
  vec3 was[2];  // his speed one and two ticks ago: what an event tells of has already slowed him
  bool on() const;
  static const char *title(int s);



  // Up at 25 and 65, and back only a little below, so that one deed does not dress and undress him.
  int step() const;




  void add(float d, const char *w);






  void set(float k);
  bool once(int k, float t);




  void hear(float dt);




























};
extern  Karma karma;

// The railway bridge that eats trucks has a name in town and speaks for itself: of every one it catches with the player at the wheel.
struct LowBridge {
  float v = 0, rest = 0;
  vec3 last{0, 0, 0};
  int caught = 0;
  void hear(float dt);


















};
extern  LowBridge lowBridge;
