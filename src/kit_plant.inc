  // ---- a works behind a fence: things of tools/cities/<name>.json ----
  // gate:       across a drive, x out to the street. w (clear width) leaf (length of the leaf, slid open to the right of who comes in; negative: left) hut (1: a guard's box on the other side)
  // watertower: r (of the tank) h (its middle) legs cols (two colours of the checks)
  // vehicle:    traffic.h puts it there: kind tank | lav
  // Any thing with "map" has that name on the big map, with "say" and "r" a line for whoever comes that near: places.h
  void townGate(const mat4 &X, const TownLook &k, bool fine);


























  void townWaterTower(const mat4 &X, const TownLook &k, bool fine);





























