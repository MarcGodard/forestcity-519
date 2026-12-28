  // ---- truck yards: what lies on the ground round plants, and the places at docks that jobs use (trades.h) ----
  // Paved ground near a plant is no plaza: worn asphalt, or concrete poured in bays. The same one for all of a plant.
  static bool yardAt(vec2 p, Finish &f);














  struct DockAt {
    vec2 p;
    float yaw;
    const char *name;
    int hard;
  };
  static const std::vector<DockAt> &docksAt();







  // Along the wall behind such a place: roller doors with numbers and rubber, painted bays, a strip of concrete for the legs of trailers, oil and tyres.
  void townDocks(const TownTile &t);









































































  // The pack knows no apron before some fire stations: concrete over the lawn there, from the door past the truck to the road.
  void townAprons(const TownTile &t);




























