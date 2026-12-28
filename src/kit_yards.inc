  // ---- before the houses of a city pack: the driveway each has, and what is planted along its front ----
  // The strips are laid by driveways() in tools/city_bake.py. Which of its tries it took is not in the pack: found again on the land itself, by the same rule.
  struct Drive {
    vec2 a, out;  // on the line of the wall, and away from it
    float half, from, to;  // its half width; where along `out` a car may stand
    float x;      // of its middle along the wall
    vec2 at(float d, float side) const;
  };
  static bool houseDrive(const TownHouse &h, Drive &d);




































  // Whether a car at p, nose or tail along f, half as long and wide as h, touches a building.
  static bool inWalls(vec2 p, vec2 f, vec2 h, const std::vector<vec2> &wall);























  // ---- planting along the front ----
  struct Bed {  // from a to b along the wall (or the porch), the street on the side of out
    const TownHouse *h;
    vec2 a, b, out;
    float x0, x1;     // the part of it to plant
    std::vector<vec2> gap;  // from, to: a door, steps, a garage
  };
  std::vector<Bed> bed;  // found while the houses are built, planted by townYards()
  // Loose, bare in winter: hydrangea, spirea and the like.
  void shrub(vec3 c, float r, float h, Rng &q);










  // Clipped or half wild evergreens: a closed dome with a ragged skin.
  void evergreen(vec3 c, float r, float h, unsigned col, float ragged, Rng &q);



























  void clipped(vec2 a, vec2 b, float half, float h, unsigned col, Rng &q, float foot = CURB);





































  static bool green(vec2 p);



  // Three houses in four. Everything stands on the ground: heights come with drape().
  void townYards(const TownTile &t);


























































































