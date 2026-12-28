#pragma once
// ============================================================================
//  SWEPT GROUND
//     What the player's plough, or in the other seasons the water of the same
//     truck, has left behind it, by squares of a metre: bare or washed ground,
//     and the ridge of snow beside it. Lies until it snows again or dries.
//     Snow::at() and the shader read it, the latter through the chart of ice.
// ============================================================================
struct Swept {
  static constexpr int S = 64;
  enum : uint8_t { BARE = 1, RIDGE = 2 };
  struct Tile {
    uint8_t c[S * S] = {};  // BARE, RIDGE
    uint8_t left[S * S] = {};  // how long yet, of 255
  };
  std::unordered_map<int64_t, std::unique_ptr<Tile>> tile;
  float tickT = 0;
  bool white = false;  // made in snow
  static int64_t key(int x, int z);
  bool any() const;
  void clear();


  int at(int x, int z) const;




  int at(float x, float z) const;
  void set(int x, int z, uint8_t v);








  // Four squares go into the second number of one of the chart: two bits each above the lowest one.
  int bits(int p, int q) const;





  int mid[2] = {1 << 30, 0};  // the middle of the chart, in its squares, see Snow::chart
  void chart(int x, int z) const;





  // The ground between a and b, h to either side, is bare. ridge: what was on it goes to the right.
  int strip(vec3 a, vec3 b, float h, bool ridge);















  void step(float dt);























};
extern  Swept swept;
