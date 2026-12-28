#pragma once
// ============================================================================
//  THE ARMY
//     Police have nothing that stops a tank. Five stars in one, or in the
//     armoured vehicle, start a clock of ten minutes of real time that no
//     screen shows: the police radio tells of it. Then two armoured vehicles
//     and a tank come from different sides, and the police pull back. Armour
//     breaks in steps, his and theirs alike: smoke, a track off, the turret
//     stuck, fire. Getting out does not stop the clock, only busted, dead or
//     police lost do. An invented unit without name or badge.
// ============================================================================
struct Army {
  static constexpr float CALL = 10 * 60, AGAIN = 8 * 60;  // seconds until they are there, and until others are
  static constexpr float THEIR_SHELL = .10f, THEIR_ROUND = .028f;  // share of what the same hit from him does to a tank: three of them against one, and they hardly miss who stands still
  enum { SMOKE = 1, TRACK, JAM, FIRE };
  static int step_(float beaten);
  struct Unit {
    bool on = false, out = false, sees = false;
    int car = -1, left = 0;  // left: rounds of this burst
    uint32_t gen = 0;
    Pilot pilot;
    float fire = 4, still = 0, drive = 0, look = 0, spread = 1, idle = 0;  // idle: seconds it has been good for nothing
  };
  Unit u[3];
  std::vector<std::pair<int, uint32_t>> wreck;  // left by their crews, game.h gives them to the traffic to clear away
  float clock = -1, again = 0;  // clock: seconds since the army was called, below 0 it has not been
  int told = 0, waves = 0, shots = 0, hits = 0;
  bool lost = false;  // one of them was left behind
  bool here = false, spent = false;  // spent: the units in the list are those of the last fight
  Rng r{4711};

  static bool steel();
  static Look soldier(Rng &r);






  // ---- what a hit does. size: 1 a shell, .3 a round of 25 mm. dir: the way it flies ----
  void hit(int i, vec3 p, vec3 dir, float size, int by);






















  // Smoke and flames of whatever has been hit, and the end of what burns.
  void burn(float dt);











  // ---- calling them ----
  void radio(const char *s);
  void home();





  void step(float dt);



























  void arrive();





























  // ---- one of them ----
  void leave(Unit &q, Vehicle &c);












  void unit(Unit &q, float dt);












































  void shoot(Unit &q, Vehicle &c, bool lav, float D);




































};
extern  Army army;

