#pragma once
// ---- London's water places: where they are, and what the ground and the ice
// do there. Built by kit_water.inc, moved by fx_water.inc ----
struct Waters {
  enum { E_JET = 10, E_DAM, E_RINK }; // Emitter::kind
  static bool here();

  // Fanshawe Dam. Its frame: x upstream across the road, y from the crest, z
  // south along the crest.
  static constexpr float DAM_X = 5499.4f, DAM_Z = -6442, CREST = 18.8f,
                         SPAN = 34.8f;
  static constexpr float FACE = -15.2f, TOE = FACE - 10.2f,
                         GATE = 10.1f; // x of the downstream face, of the foot
                                       // of the chutes, of the gates
  static mat4 dam();
  static bool onDam(vec2 p); // it has its own parapets
  static const std::vector<float> &piers();

  // Contour lines run past a dam as if it were not there, so the road sagged by
  // four metres in its middle. The heights are levelled as they are read; water
  // stays where it is.
  static void level(Town &t);

  // The rink at the market. Its frame: x along Talbot Street, z away from it; y
  // from the ice.
  static constexpr float
      RINK_L = 18,
      RINK_W = 18.5f, GAP0 = 1.2f,
      GAP1 = 3.4f; // gap in the boards, along the side at Talbot Street
  static mat4 rink();

  static constexpr int ICE = -7; // Solid::house of what is there in winter only
  static bool onIce(vec3 p);

  // The jets, on the west bank of the Forks. Small ones 7:00 to 23:00, the big
  // one five minutes in fifteen, all off in winter.
  static constexpr float JET_X = -649, JET_Z = 196.4f;
  static bool jets();

  // Engine 86, inside the fence the map has. x: ahead, y from the grass.
  static mat4 engine();

  // Sifton Bog: the boardwalk as OpenStreetMap has it, from the parking lot to
  // the pond.
  static const std::vector<vec2> &walk();

  static bool bog(const TownTile &t);
  static float offWalk(vec2 q);

  // Nothing the map or its baker planted stands here.
  static bool keepOff(vec2 p);
};
void levelRinks(Town &t); // grounds.h
