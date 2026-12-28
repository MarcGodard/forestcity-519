#pragma once
// ============================================================================
//  11b. SHOPPING
//     Every shop a city pack knows sells something at its door: what, stands
//     in the pack (SELLS in tools/city_shops.py). Prices, hours and wares hang
//     on the shop itself, so the same door offers the same thing tomorrow.
// ============================================================================

// Clothes and hair by the number of the outfit he bought, 0 what his karma gives him. Kept in the save.
Look dressed(const Person &me, int outfit, int hair, int step);


















       bool prowls(vec3 door);  // burgle.h: by night, the hours read: the next E is for the door itself
       int storyOff(vec3 door);  // stories.h: percent he gets off there, for old times' sake
struct Shopping {
  struct Door {
    vec3 p;
    char sells;
    int name;
    uint32_t seed;
    float yaw;  // the way out
    const Week *week;  // its real hours, or none
  };
  std::vector<Door> door;  // within reach of the player
  int outfit = 0, hair = 0;
  Person me;
  vec3 mid{1e9f, 0, 0};
  float restT = 0, signT = 0;  // signT: he reads the hours on the door
  uint32_t sign = 0;           // which one
  Rng luck{(uint32_t)time(nullptr)};
  std::string teller;  // the bank whose door he has just gone through, see Game::menu

  void dress(int o, int h);





  static void equip(Look &l);







  int shelf = 0;  // what of it he looks at
  int season = -1;
  void weather();



  static bool shut(char k, float h, int &at);










  static constexpr unsigned GOLD = 0xe6c34a;
  static bool isBank(const char *name);





  static bool bank(const TownHouse::Shop &s);  // the pack has them as offices that sell nothing. A capital: a chain, and so an invented name
  static bool doorOf(const TownHouse &h, const Town::Shop &s, Door &o);






  static bool open(const Door &d);



  void look_(vec3 c);

















  const Week *weekAt(vec3 p, char sells);






  void sold(const char *what, const std::string &line, unsigned col = 0xf5c22a);





  void handed(int k);






  void step(float dt);















































































































































};
extern  Shopping shopping;
