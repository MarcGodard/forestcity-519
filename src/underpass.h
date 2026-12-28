#pragma once
// ============================================================================
//  STREETS BELOW THE TRACKS
//     A cut in the land of a city pack: the street goes down between two walls
//     and passes under a lid that carries tracks and, sometimes, another
//     street. Only the depth is kept here: Town::lift() takes it off the land,
//     so whatever goes by the ground goes down with it, and Town::land() is
//     what lies on top. Made by tools/city_under.py, built in kit_under.inc.
//     A railway in a cutting (rail) is the other way round: under its lid
//     lift() is the street on top, and only who asks from below it gets the
//     floor. Without a lid it also makes a wall between two streets: on one
//     side it is cut into the land, on the other it lies as high as that.
// ============================================================================
struct Underpass {
  static constexpr float
      LID = .8f,
      WALK = 2.2f, WALL = .3f,
      BERM = .25f; // LID, WALK, WALL as in tools/city_under.py; BERM: the wall
                   // between carriageway and pavement
  enum Zone { OUT, ROAD, PATH };
  std::vector<vec2> p, n; // stations along the middle, and the way to its right
  std::vector<float> d, s; // how deep the street lies there, and metres along
  std::vector<vec2> over;  // streets on the lid: from, to
  float R = 0, W = 0;      // half of the carriageway; to the wall
  float l0 = 0, l1 = 0;    // the lid: from and to, metres along
  int look = 0;
  bool rail = false; // d is then the height of its floor, no depth
  float fade = 14;   // metres in which it leaves the land
  vec2 lo, hi;
  void make(const std::vector<float> &axis);

  // Which side of the line across the street at station i, metres; above 0 is
  // further on.
  float past(size_t i, vec2 q) const;
  // Metres along, and off the middle to the right. False: before its beginning
  // or past its end.
  bool find(float x, float z, float &along, float &off,
            size_t *at = nullptr) const;

  Zone zone(float off) const;
  static float share(Zone z); // the pavements stay higher, as they do there
  float deep(float along) const;

  vec2 at(float along, float off, vec2 *right = nullptr) const;

  // Metres the ground lies below the land at a place, and how that changes on
  // the way east and south.
  float sunk(float x, float z, vec2 *slope = nullptr) const;

  bool lidded(float along) const;
  float share(float along) const; // of the way down, where it begins and ends
};
