#pragma once
// ============================================================================
//  11c. GOOD DEEDS
//     A quiet hour in a church, an old lady who wants to get over the road,
//     a box of food from the grocer to people who need it. Where the churches
//     and kitchens are stands in the city pack (poi 12 and 13).
// ============================================================================
struct Deeds {
  static constexpr unsigned GOOD = 0x7af08a;
  bool hinted = false;  // of the first one, in this game
  int prayed = 0;     // day of the last visit to a church
  CastMember lady;
  int ladySt = 0;  // 1 waits at the kerb, 2 on his arm, 3 over the road and on her way
  vec3 a, b;       // the crosswalk
  int nd = -1, ph = 0;
  float ladyT = 25, wait = 0, lone = 0;
  Rng r{(uint32_t)time(nullptr) * 31u};

  void reset(int day, bool food);
  static void gift(const char *who);





  static void good(float k, const char *why, const std::string &line, const char *who);






  static const Town::Place *nearest(int kind);






  static vec3 door(const Town::Place &q);
  static Look ladyLook(Rng &r);





















  // The church he is at: its building, if the map drew one there as a church, else the bare spot before its door.
  struct Church {
    const Town::Place *poi = nullptr;
    bool built = false;
    float base = 0;
    Kit::Church c;
    std::vector<vec2> p;
    vec3 spot(vec2 q, float y = 0) const;




  } at;
  std::vector<vec3> way;  // the way in, the next point first
  bool sits = false;      // no room to walk into: the hour begins at the door
  float goT = 0, slowT = 0, near_ = 0;
  void find(const Town::Place *q);

















  static float off(const std::vector<vec2> &p, vec2 q);









  // Round the corners of a building to the door that is the least walk away.
  void route();














































  void hour(const std::string &name);







  void church(float dt);

























  // Something else at arm's length that E is for: it comes first.
  bool nearer() const;





  void stop();
  void step_(float dt, const std::string &name);
































  void food();




















  bool lost(vec3 p) const;
  // Somebody at a crosswalk he is walking up to.
  void seat();















  static bool clear(vec3 a, vec3 b);





  void old(float dt);





























































  void step(float dt);























  void draw(MB &m, const Snap &s, const View &v);


};
extern  Deeds deeds;
