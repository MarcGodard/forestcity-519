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
  static int64_t key(int x, int z) { return (int64_t)(x >> 6) << 32 ^ (uint32_t)(z >> 6); }
  bool any() const { return !tile.empty(); }
  void clear() {
    if (any()) tile.clear(), R.iceAgain = true;
  }
  int at(int x, int z) const {
    if (tile.empty()) return 0;
    const auto f = tile.find(key(x, z));
    return f == tile.end() ? 0 : f->second->c[(z & 63) * S + (x & 63)];
  }
  int at(float x, float z) const { return at((int)floorf(x), (int)floorf(z)); }
  void set(int x, int z, uint8_t v) {
    auto &t = tile[key(x, z)];
    if (!t) t.reset(new Tile);
    const int i = (z & 63) * S + (x & 63);
    t->left[i] = 255;
    if (t->c[i] == v) return;
    t->c[i] = v;
    chart(x, z);
  }
  // Four squares go into the second number of one of the chart: two bits each above the lowest one.
  int bits(int p, int q) const {
    int o = 0;
    if (any())
      for (int k = 0; k < 4; k++) o |= at(p * 2 + (k & 1), q * 2 + (k >> 1)) << (1 + 2 * k);
    return o;
  }
  int mid[2] = {1 << 30, 0};  // the middle of the chart, in its squares, see Snow::chart
  void chart(int x, int z) const {
    const int p = x >> 1, q = z >> 1, N = Renderer::ICE;
    if (p < mid[0] - N / 2 || p >= mid[0] + N / 2 || q < mid[1] - N / 2 || q >= mid[1] + N / 2) return;
    float &y = R.iceMap[(size_t)((q & (N - 1)) * N + (p & (N - 1)))].y;
    y = (float)(((int)y & 1) | bits(p, q)), R.iceNew = true;
  }
  // The ground between a and b, h to either side, is bare. ridge: what was on it goes to the right.
  int strip(vec3 a, vec3 b, float h, bool ridge) {
    const vec2 A{a.x, a.z}, d = vec2{b.x, b.z} - A;
    const float L = std::max(.01f, len(d));
    const vec2 u = d * (1 / L), v{-u.y, u.x};
    int n = 0;
    const float r = h + 1.2f;
    for (int z = (int)floorf(std::min(a.z, b.z) - r); z <= (int)floorf(std::max(a.z, b.z) + r); z++)
      for (int x = (int)floorf(std::min(a.x, b.x) - r); x <= (int)floorf(std::max(a.x, b.x) + r); x++) {
        const vec2 w = vec2{x + .5f, z + .5f} - A;
        const float s = dot(w, u), o = dot(w, v);
        if (s < -.5f || s > L + .5f) continue;
        if (fabsf(o) < h) n += !(at(x, z) & BARE), set(x, z, BARE);
        else if (ridge && o >= h && o < h + 1 && !(at(x, z) & BARE)) set(x, z, RIDGE);
      }
    return n;
  }
  void step(float dt) {
    if (tile.empty() || (tickT += dt) < 1) return;
    const bool snows = gEnv.rain > .1f && gEnv.white > .5f;
    if (white != (gEnv.snow > .5f)) return clear();
    // new snow covers it in ten minutes of play, a washed street dries in three
    const float gone = white ? snows ? gEnv.rain * 255 / 600 : 0 : gEnv.rain > .1f ? 60 : 255 / 180.f;
    static float owed = 0;
    owed += gone * tickT, tickT = 0;
    const int n = (int)owed;
    if (!n) return;
    owed -= n;
    for (auto i = tile.begin(); i != tile.end();) {
      bool left = false;
      const int X = (int)(i->first >> 32) * S, Z = (int)(int32_t)(uint32_t)i->first * S;
      Tile &t = *i->second;
      for (int k = 0; k < S * S; k++)
        if (t.c[k]) {
          if (t.left[k] > n) t.left[k] = (uint8_t)(t.left[k] - n), left = true;
          else t.c[k] = 0, chart(X + (k & 63), Z + (k >> 6));
        }
      if (left) ++i;
      else i = tile.erase(i);
    }
  }
};
static Swept swept;
