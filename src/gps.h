#pragma once
// ============================================================================
//  20b. TURN BY TURN
//     What a small screen on the dash says about the way the map has already
//     found (Chart::routing): the next turn, how far, into which street. The
//     turns are read off the lanes of the route on the thread that looks for
//     it, so a picture only measures how far along he is.
// ============================================================================

struct Gps {
  enum Way { STRAIGHT, KEEP_L, KEEP_R, LEFT, RIGHT, ROUND, BACK };
  struct Turn {
    float at, till;  // metres from the start of the route: where it begins, and where the street after it does
    int way;
    float ang;  // to the right of straight on, for the arrow
    std::string onto;
  };
  struct Route {
    std::vector<vec3> way;
    std::vector<float> d;  // metres to each point of it
    std::vector<Turn> turn;
  };
  static bool on;

  static std::string call(const std::string &s);








  static Route plan(vec3 from, vec3 to, vec3 head);





























































  static std::string far_(float m);





  static float along(const Route &r, size_t i, vec3 p);




  static void arrow(float x, float y, float s, const Turn *t, vec4 c);

















  float a = 0, said = 0;
  std::string was;
  // Just above the round map; whatever stood there moves up (Hud::gps).
  void draw(const Route &r, size_t at, vec3 me, bool shown);

























};

extern  Gps gps;
