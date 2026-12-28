#pragma once
// ---- damage to the buildings of a city pack: which walls are broken in, what has come down. Kept by number, so a house stays as it is while its tile is dropped
// and made again. Written by the game, read by the workers that build tiles.
static const float RUBBLE = .24f;  // what is left of a house lies so high on the ground, for wheels and feet: no higher than a car rides up
float cross2(vec2 a, vec2 b);
struct Hole {
  int wall, seed;     // wall: from corner wall + 1 to corner wall, as Kit::townWalls runs
  float x, y, w, h;   // middle along the wall, foot above the pavement, size
};
struct Wreck {
  float hurt = 0, at = -9;  // of what it can take; when it was last struck, not leaned on
  bool down = false;
  std::vector<Hole> hole;
};
struct Wrecks {
  std::unordered_map<int, Wreck> all;
  std::set<int> news;  // struck by this player since net.h looked last
  mutable std::mutex mx;
  static const int PER = 4096;    // houses to a tile
  static const int PIECE = 3584;  // from there on: what stands on playgrounds and trodden places of the tile, piece by piece
  struct Piece {
    int id, thing, row;  // row: of its "set", -1: the thing itself
    vec3 p;
    float r;
    bool light;  // a car at speed is enough
  };
  static const std::vector<Piece> &pieces();






























  static const Piece *piece(int id);





  static int pieceOf(const TownThing &q, int row);






  static vec2 at(int id);



  static int id(const TownTile &t, int house);
  static const TownHouse &house(int id);
  Wreck of(int id) const;




  std::vector<vec2> burnt() const;






  // From another player's game. Holes come from a stranger: only what fits the house stays.
  bool take(int id, const Wreck &w);















  bool mend(int id);



  std::vector<int> hurt() const;





  // Whether upper floors that are a building of their own stand on it: they would stay in the air.
  static bool carries(int id);





















  static bool shell(const TownHouse &h);  // the bandshell: round, so no holes, but down after five shells of the tank
  // What it takes to bring it down, or 0 for what only loses pieces of its walls.
  static float strength(int id);













  // A blow at p, w wide and hi high from its foot at p.y. Returns whether anything changed; down: it has just fallen.
  bool strike(int id, vec3 p, float w, float hi, float power, bool &down);





































  static bool fit(const TownHouse &h, Hole &o, float L);






};
extern  Wrecks gWrecks;
