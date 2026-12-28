  // ---- billboards along the roads (cities/<name>.boards.json). The prototype looks along +x; pictures, and whatever only one with two faces has, hang on the tag ----
  static constexpr float BW = 6.1f, BH = 3.05f, BY = 2.7f, MW = 7.3f, MH = 3.65f, MY = 5.6f;  // poster and foot of it: on a frame, on a mast
  static bool isBoard(int kind);
  void boardWalk(MB &m, float s, float y, float w, bool lamps);













  void boardProp(int kind);























  void boardFaces(int kind, uint32_t tag);


















  void adBoards(const TownTile &t);














